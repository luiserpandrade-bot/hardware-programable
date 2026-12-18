library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

entity semaforo_dia is
    Port (
        clk   : in  STD_LOGIC;                -- 100 MHz Nexys A7
        reset : in  STD_LOGIC;                -- Activo en alto
        btn_dec5 : in STD_LOGIC;              -- Boton: restar 5 s / saltar estado

        -- 7-seg multiplexados (activo en bajo)
        seg : out STD_LOGIC_VECTOR(0 to 6); -- CA..CG
        an  : out STD_LOGIC_VECTOR(7 downto 0); -- AN7..AN0 (activo en bajo)

        -- LEDs Norte
        led_n_rojo     : out STD_LOGIC;
        led_n_amarillo : out STD_LOGIC;
        led_n_verde    : out STD_LOGIC;

        -- LEDs Sur
        led_s_rojo     : out STD_LOGIC;
        led_s_amarillo : out STD_LOGIC;
        led_s_verde    : out STD_LOGIC;

        -- LEDs Este
        led_e_rojo     : out STD_LOGIC;
        led_e_amarillo : out STD_LOGIC;
        led_e_verde    : out STD_LOGIC;

        -- LEDs Oeste
        led_o_rojo     : out STD_LOGIC;
        led_o_amarillo : out STD_LOGIC;
        led_o_verde    : out STD_LOGIC
    );
end semaforo_dia;

architecture Behavioral of semaforo_dia is

    -- ======= FSM semaforo =======
    type state_type is (NS_VERDE, NS_AMARILLO, EO_VERDE, EO_AMARILLO);
    signal current_state, next_state : state_type := NS_VERDE;

    signal counter : integer range 0 to 10 := 10;

    -- ======= Relojes / divisores =======
    constant CLK_FREQ_HZ          : integer := 100_000_000;  -- Nexys A7
    -- Tick 1 Hz:
    constant ONE_HZ_DIV_MAX       : integer := CLK_FREQ_HZ - 1;
    signal one_hz_div             : integer range 0 to ONE_HZ_DIV_MAX := 0;
    signal tick_1s                : STD_LOGIC := '0';

    -- Multiplexado ~1 kHz por digito (8 digitos ? 8 kHz total)
    constant DIGITOS               : integer := 8;
    constant REFRESH_PER_DIGIT_HZ : integer := 1000;
    constant REFRESH_DIV_MAX      : integer := (CLK_FREQ_HZ / (REFRESH_PER_DIGIT_HZ * DIGITOS)) - 1; -- ~12500-1
    signal refresh_div            : integer range 0 to REFRESH_DIV_MAX := 0;
    signal mux_idx                : unsigned(2 downto 0) := (others => '0');  -- 0..7

    -- Buffer de digitos (0..9; 10=blank)
    type digit_array is array (0 to 7) of integer range 0 to 10;
    signal digits : digit_array := (others => 10); -- 10 = blanco

    -- ======= Decodificador 7-seg activo en bajo (CA..CG) =======
    -- OJO: valida que el orden de pines CA..CG de tu placa coincida con este mapa.
    function bcd_to_7seg_active_low(n: integer) return STD_LOGIC_VECTOR is
        -- 0=>"0000001" 1=>"1001111" 2=>"0010010" 3=>"0000110"
        -- 4=>"1001100" 5=>"0100100" 6=>"0100000" 7=>"0001111"
        -- 8=>"0000000" 9=>"0000100" blank=>"1111111"
        variable segs : STD_LOGIC_VECTOR(6 downto 0);
    begin
        case n is
            when 0  => segs := "0000001";
            when 1  => segs := "1001111";
            when 2  => segs := "0010010";
            when 3  => segs := "0000110";
            when 4  => segs := "1001100";
            when 5  => segs := "0100100";
            when 6  => segs := "0100000";
            when 7  => segs := "0001111";
            when 8  => segs := "0000000";
            when 9  => segs := "0000100";
            when others => segs := "1111111";
        end case;
        return segs;
    end function;

    -- ======= Sincronizacion / debounce / one-shot del boton =======
    constant DEBOUNCE_TICKS : integer := CLK_FREQ_HZ / 200; -- ~5 ms
    signal btn_sync0, btn_sync1 : STD_LOGIC := '0';
    signal btn_stable           : STD_LOGIC := '0';
    signal btn_stable_prev      : STD_LOGIC := '0';
    signal btn_pulse            : STD_LOGIC := '0';
    signal db_cnt               : integer range 0 to DEBOUNCE_TICKS := 0;

begin
    -- ======= Generador de tick 1 Hz =======
    process(clk)
    begin
        if rising_edge(clk) then
            if one_hz_div = ONE_HZ_DIV_MAX then
                one_hz_div <= 0;
                tick_1s    <= '1';
            else
                one_hz_div <= one_hz_div + 1;
                tick_1s    <= '0';
            end if;
        end if;
    end process;

    -- ======= Sincronizar boton a clk (2 FFs) =======
    process(clk)
    begin
        if rising_edge(clk) then
            btn_sync0 <= btn_dec5;
            btn_sync1 <= btn_sync0;
        end if;
    end process;

    -- ======= Debounce por tiempo =======
    process(clk)
    begin
        if rising_edge(clk) then
            if btn_sync1 = btn_stable then
                db_cnt <= 0; -- sin cambio
            else
                if db_cnt = DEBOUNCE_TICKS then
                    btn_stable <= btn_sync1; -- aceptar nuevo nivel
                    db_cnt <= 0;
                else
                    db_cnt <= db_cnt + 1;
                end if;
            end if;
        end if;
    end process;

    -- ======= One-shot en flanco ascendente del boton (despues del debounce) =======
    process(clk, reset)
    begin
        if reset = '1' then
            btn_stable_prev <= '0';
            btn_pulse       <= '0';
        elsif rising_edge(clk) then
            btn_pulse <= '0';
            if (btn_stable = '1') and (btn_stable_prev = '0') then
                btn_pulse <= '1';
            end if;
            btn_stable_prev <= btn_stable;
        end if;
    end process;

    -- ======= FSM + contador (prioridad al boton) =======
    process(clk, reset)
    begin
        if reset = '1' then
            current_state <= NS_VERDE;
            counter       <= 10;
        elsif rising_edge(clk) then
            -- 1) Boton: restar 5s o saltar estado si quedan <5s
            if btn_pulse = '1' then
                if counter >= 5 then
                    counter <= counter - 5;
                else
                    current_state <= next_state;
                    counter       <= 10;
                end if;

            -- 2) Tictac de 1 Hz
            elsif tick_1s = '1' then
                if counter > 0 then
                    counter <= counter - 1;
                else
                    current_state <= next_state;
                    counter       <= 10;
                end if;
            end if;
        end if;
    end process;

    -- ======= Siguiente estado =======
    process(current_state)
    begin
        case current_state is
            when NS_VERDE     => next_state <= NS_AMARILLO;
            when NS_AMARILLO  => next_state <= EO_VERDE;
            when EO_VERDE     => next_state <= EO_AMARILLO;
            when EO_AMARILLO  => next_state <= NS_VERDE;
        end case;
    end process;

    -- ======= LEDs segun estado (duplicados por eje) =======
    process(current_state)
        -- senales intermedias por eje
        variable ns_r, ns_y, ns_g : STD_LOGIC := '0';
        variable eo_r, eo_y, eo_g : STD_LOGIC := '0';
    begin
        -- por defecto apagado
        ns_r := '0'; ns_y := '0'; ns_g := '0';
        eo_r := '0'; eo_y := '0'; eo_g := '0';

        case current_state is
            when NS_VERDE =>
                ns_g := '1';     -- N/S verde
                eo_r := '1';     -- E/O rojo
            when NS_AMARILLO =>
                ns_y := '1';     -- N/S amarillo
                eo_r := '1';     -- E/O rojo
            when EO_VERDE =>
                eo_g := '1';     -- E/O verde
                ns_r := '1';     -- N/S rojo
            when EO_AMARILLO =>
                eo_y := '1';     -- E/O amarillo
                ns_r := '1';     -- N/S rojo
        end case;

        -- Duplicacion: N y S iguales; E y O iguales
        led_n_rojo     <= ns_r;  led_s_rojo     <= ns_r;
        led_n_amarillo <= ns_y;  led_s_amarillo <= ns_y;
        led_n_verde    <= ns_g;  led_s_verde    <= ns_g;

        led_e_rojo     <= eo_r;  led_o_rojo     <= eo_r;
        led_e_amarillo <= eo_y;  led_o_amarillo <= eo_y;
        led_e_verde    <= eo_g;  led_o_verde    <= eo_g;
    end process;

    -- ======= Calculo de digitos a mostrar (dos digitos, resto en blanco) =======
    process(counter)
        variable d, u : integer;
    begin
        d := counter / 10;
        u := counter mod 10;

        digits <= (others => 10); -- blanco
        digits(0) <= u;           -- AN0 = unidades
        digits(1) <= d;           -- AN1 = decenas
    end process;

    -- ======= Multiplexado de 8 digitos =======
    -- divisor de refresco
    process(clk)
    begin
        if rising_edge(clk) then
            if refresh_div = REFRESH_DIV_MAX then
                refresh_div <= 0;
                mux_idx     <= mux_idx + 1; -- 0..7
            else
                refresh_div <= refresh_div + 1;
            end if;
        end if;
    end process;

    -- seleccion de digito y anodos (activo en bajo)
    process(mux_idx, digits)
        variable an_v : STD_LOGIC_VECTOR(7 downto 0);
        variable seg_v: STD_LOGIC_VECTOR(6 downto 0);
        variable idx  : integer := to_integer(mux_idx);
    begin
        an_v := (others => '1');  -- todos apagados
        an_v(idx) := '0';         -- habilita uno (activo en bajo)

        seg_v := bcd_to_7seg_active_low(digits(idx));

        an  <= an_v;
        seg <= seg_v;
        -- dp eliminado
    end process;

end Behavioral;