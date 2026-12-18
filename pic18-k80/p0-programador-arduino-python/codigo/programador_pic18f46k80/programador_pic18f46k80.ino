/*
  Programador ICSP para PIC18F46K80 con Arduino Nano  -  FASE 2
  Firmware del Nano. Se maneja desde el PC con programar_pic18k80.py

  Qué hace: borrar el chip, escribir filas de 64 bytes, leer, escribir bytes de
  configuración y los 8 bytes de ID. El Nano NO guarda el .hex: el script del PC
  lo lee y se lo manda fila por fila.

  Fuente: PIC18FXXK80 Flash Memory Programming Specification (DS39972B)
    Borrado por bloques ...... sección 3.1.1, Tablas 3-1 a 3-7, Figura 3-1 (pp. 16-18)
    Escritura de código ...... sección 3.2.1, Tabla 3-11 (p. 23)
    ID ....................... sección 3.4, Tabla 3-14 (p. 28)
    Bits de configuración .... sección 3.6, Tabla 3-15 (p. 29)
    Lectura .................. sección 4.1, Tabla 4-1 (p. 30)
    Tiempos .................. sección 6.0, pp. 47-48

  Cableado (igual que en la Fase 1): D8 -> MCLR (pin 1, con 10 k a VDD),
  D9 -> PGC (pin 39), D10 -> PGD (pin 40). VDD, VSS y VCAP como en la guía.

  PROTOCOLO (una línea de texto por comando, terminada en \n, 115200 baudios)
    P                  responde OK (comprobar enlace)
    B                  entra en modo programación y lee el ID  ->  OK 61 06
    X                  sale del modo programación y deja correr el chip
    E                  borra todo el chip (bloques 0-3, boot y configuración)
    W aaaaaa <128 hex> escribe una fila de 64 bytes (aaaaaa múltiplo de 0x40, < 0x10000)
    D <16 hex>         escribe los 8 bytes de ID (200000h)
    C aaaaaa bb        escribe un byte de configuración (300000h - 30000Dh)
    R aaaaaa nn        lee nn bytes (1 a 64, en hex) desde aaaaaa  ->  OK <hex>
*/

#define PIN_MCLR 8
#define PIN_PGC  9
#define PIN_PGD  10

#define T_US 2                 // semiperiodo de PGC (el mínimo del fabricante es 40 ns)
#define CLAVE_LVP 0x4D434850UL

#define P9_CODIGO_MS   2       // P9  mínimo 1 ms   (escritura de código)
#define P9A_CONFIG_MS  6       // P9A mínimo 5 ms   (ID y bits de configuración)
#define P11_BORRADO_MS 15      // P11 mínimo 5 ms   (borrado de un bloque)

static bool enLVP = false;
static bool escrituraActiva = false;
static uint8_t fila[64];

// ---------------------------------------------------------------------------
// Nivel bajo (igual que la Fase 1 corregida: PGD estable antes del flanco de subida)
// ---------------------------------------------------------------------------
static void pulsoBit(uint8_t bit) {
  digitalWrite(PIN_PGD, bit ? HIGH : LOW);
  delayMicroseconds(T_US);
  digitalWrite(PIN_PGC, HIGH);
  delayMicroseconds(T_US);
  digitalWrite(PIN_PGC, LOW);
  delayMicroseconds(T_US);
}

static void enviarLsbPrimero(uint16_t valor, uint8_t nBits) {
  for (uint8_t i = 0; i < nBits; i++) pulsoBit((valor >> i) & 1);
}

// Comando 0000: el chip ejecuta una instrucción de 16 bits
static void instruccionNucleo(uint16_t instr) {
  enviarLsbPrimero(0x0, 4);
  enviarLsbPrimero(instr, 16);
}

// Comandos 1100 / 1101 / 1111: escritura de tabla
static void escrituraTabla(uint8_t cmd4, uint16_t palabra) {
  enviarLsbPrimero(cmd4, 4);
  enviarLsbPrimero(palabra, 16);
}

static void apuntarTabla(uint32_t dir) {
  instruccionNucleo(0x0E00 | ((dir >> 16) & 0xFF));
  instruccionNucleo(0x6EF8);
  instruccionNucleo(0x0E00 | ((dir >> 8) & 0xFF));
  instruccionNucleo(0x6EF7);
  instruccionNucleo(0x0E00 | (dir & 0xFF));
  instruccionNucleo(0x6EF6);
}

static uint8_t leerTablaPostInc() {
  enviarLsbPrimero(0b1001, 4);
  enviarLsbPrimero(0x00, 8);
  pinMode(PIN_PGD, INPUT);
  delayMicroseconds(T_US);
  uint8_t v = 0;
  for (uint8_t i = 0; i < 8; i++) {
    digitalWrite(PIN_PGC, HIGH);
    delayMicroseconds(T_US);
    if (digitalRead(PIN_PGD)) v |= (1 << i);
    digitalWrite(PIN_PGC, LOW);
    delayMicroseconds(T_US);
  }
  pinMode(PIN_PGD, OUTPUT);
  digitalWrite(PIN_PGD, LOW);
  return v;
}

// ---------------------------------------------------------------------------
// Entrada y salida del modo de programación
// ---------------------------------------------------------------------------
static void entrarLVP() {
  pinMode(PIN_PGC, OUTPUT);  digitalWrite(PIN_PGC, LOW);
  pinMode(PIN_PGD, OUTPUT);  digitalWrite(PIN_PGD, LOW);
  pinMode(PIN_MCLR, OUTPUT); digitalWrite(PIN_MCLR, LOW);
  delay(5);
  for (int8_t i = 31; i >= 0; i--) pulsoBit((CLAVE_LVP >> i) & 1);
  digitalWrite(PIN_MCLR, HIGH);
  delayMicroseconds(100);
  enLVP = true;
  escrituraActiva = false;
}

static void salirLVP() {
  if (escrituraActiva) instruccionNucleo(0x947F);   // BCF EECON1, WREN
  digitalWrite(PIN_PGC, LOW);
  digitalWrite(PIN_PGD, LOW);
  digitalWrite(PIN_MCLR, LOW);
  delay(5);
  pinMode(PIN_PGC, INPUT);
  pinMode(PIN_PGD, INPUT);
  digitalWrite(PIN_MCLR, HIGH);
  enLVP = false;
  escrituraActiva = false;
}

// ---------------------------------------------------------------------------
// Borrado (Tablas 3-1 a 3-7). Los registros de control están en 3C0004h-3C0006h.
// El valor que se escribe en 3C0006h es siempre 80h; (3C0005h,3C0004h) elige el bloque.
// ---------------------------------------------------------------------------
static void escribirRegBorrado(uint8_t tblptrl, uint8_t valor) {
  instruccionNucleo(0x0E00 | tblptrl);
  instruccionNucleo(0x6EF6);
  escrituraTabla(0b1100, ((uint16_t)valor << 8) | valor);
}

static void borrarBloque(uint8_t alto, uint8_t bajo) {
  apuntarTabla(0x3C0004);
  escrituraTabla(0b1100, ((uint16_t)bajo << 8) | bajo);   // 3C0004h
  escribirRegBorrado(0x05, alto);                          // 3C0005h
  escribirRegBorrado(0x06, 0x80);                          // 3C0006h: inicia la secuencia
  instruccionNucleo(0x0000);                               // NOP
  enviarLsbPrimero(0x0, 4);                                // al bajar el 4º PGC empieza el borrado
  delay(P11_BORRADO_MS);                                   // PGD y PGC en bajo mientras dura
  delayMicroseconds(200);                                  // P10
  enviarLsbPrimero(0x0000, 16);                            // termina el comando
}

static void borrarTodo() {
  borrarBloque(0x01, 0x04);   // bloque 0
  borrarBloque(0x02, 0x04);   // bloque 1
  borrarBloque(0x04, 0x04);   // bloque 2
  borrarBloque(0x08, 0x04);   // bloque 3
  borrarBloque(0x00, 0x05);   // boot block
  borrarBloque(0x00, 0x02);   // bits de configuración
}

// ---------------------------------------------------------------------------
// Escritura
// ---------------------------------------------------------------------------
// NOP con el 4º PGC en alto durante 'ms' (P9 / P9A) y luego en bajo P10 (Figura 3-4)
static void iniciarProgramacion(uint16_t ms) {
  pulsoBit(0); pulsoBit(0); pulsoBit(0);
  digitalWrite(PIN_PGD, LOW);
  digitalWrite(PIN_PGC, HIGH);
  delay(ms);
  digitalWrite(PIN_PGC, LOW);
  delayMicroseconds(200);
  enviarLsbPrimero(0x0000, 16);
}

static void accesoCodigoYEscritura() {
  instruccionNucleo(0x8E7F);   // BSF EECON1, EEPGD
  instruccionNucleo(0x9C7F);   // BCF EECON1, CFGS
  instruccionNucleo(0x847F);   // BSF EECON1, WREN
  escrituraActiva = true;
}

// 64 bytes: 31 palabras con 1101 (post-incremento) y la última con 1111 (inicia programación)
static void escribirFila(uint32_t dir, const uint8_t *d) {
  accesoCodigoYEscritura();
  apuntarTabla(dir);
  for (uint8_t i = 0; i < 31; i++) {
    escrituraTabla(0b1101, d[2 * i] | ((uint16_t)d[2 * i + 1] << 8));
  }
  escrituraTabla(0b1111, d[62] | ((uint16_t)d[63] << 8));
  iniciarProgramacion(P9_CODIGO_MS);
}

// ID: solo hace falta cargar los 8 primeros bytes del buffer (Tabla 3-14)
static void escribirID(const uint8_t *d) {
  accesoCodigoYEscritura();
  apuntarTabla(0x200000);
  for (uint8_t i = 0; i < 3; i++) {
    escrituraTabla(0b1101, d[2 * i] | ((uint16_t)d[2 * i + 1] << 8));
  }
  escrituraTabla(0b1111, d[6] | ((uint16_t)d[7] << 8));
  iniciarProgramacion(P9A_CONFIG_MS);
}

// Configuración: byte a byte; par -> byte bajo de la carga, impar -> byte alto (Tabla 3-15)
static void escribirConfig(uint32_t dir, uint8_t valor) {
  instruccionNucleo(0x8E7F);   // BSF EECON1, EEPGD
  instruccionNucleo(0x8C7F);   // BSF EECON1, CFGS
  instruccionNucleo(0x847F);   // BSF EECON1, WREN
  escrituraActiva = true;
  apuntarTabla(dir);
  uint16_t palabra = (dir & 1) ? ((uint16_t)valor << 8) : valor;
  escrituraTabla(0b1111, palabra);
  iniciarProgramacion(P9A_CONFIG_MS);
}

// ---------------------------------------------------------------------------
// Comandos de texto
// ---------------------------------------------------------------------------
static int nibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

static bool leerHex(const char *s, uint8_t nDigitos, uint32_t &salida) {
  uint32_t v = 0;
  for (uint8_t i = 0; i < nDigitos; i++) {
    int n = nibble(s[i]);
    if (n < 0) return false;
    v = (v << 4) | n;
  }
  salida = v;
  return true;
}

static void imprimirHex8(uint8_t v) {
  const char hex[] = "0123456789ABCDEF";
  Serial.print(hex[v >> 4]);
  Serial.print(hex[v & 0x0F]);
}

static void error(const char *msg) {
  Serial.print("ERR ");
  Serial.println(msg);
}

static void procesarLinea(const char *l, uint8_t n) {
  if (n == 0) return;
  char c = l[0];

  if (c == 'P') { Serial.println("OK"); return; }

  if (c == 'B') {
    if (enLVP) salirLVP();
    entrarLVP();
    apuntarTabla(0x3FFFFE);
    uint8_t id1 = leerTablaPostInc();
    uint8_t id2 = leerTablaPostInc();
    if (!(id2 == 0x61 && (id1 >> 5) == 0)) {
      salirLVP();
      Serial.print("ERR ID inesperado: DEVID2=");
      imprimirHex8(id2);
      Serial.print(" DEVID1=");
      imprimirHex8(id1);
      Serial.println();
      return;
    }
    Serial.print("OK ");
    imprimirHex8(id2); Serial.print(' '); imprimirHex8(id1);
    Serial.println();
    return;
  }

  if (!enLVP) { error("primero envia B"); return; }

  if (c == 'X') { salirLVP(); Serial.println("OK"); return; }

  if (c == 'E') { borrarTodo(); Serial.println("OK"); return; }

  if (c == 'W') {                       // W aaaaaa <128 hex>
    uint32_t dir;
    if (n != 2 + 6 + 1 + 128 || !leerHex(l + 2, 6, dir)) { error("formato W"); return; }
    if (dir >= 0x10000UL || (dir & 0x3F)) { error("direccion W"); return; }
    for (uint8_t i = 0; i < 64; i++) {
      uint32_t b;
      if (!leerHex(l + 9 + 2 * i, 2, b)) { error("hex W"); return; }
      fila[i] = b;
    }
    escribirFila(dir, fila);
    Serial.println("OK");
    return;
  }

  if (c == 'D') {                       // D <16 hex>
    if (n != 2 + 16) { error("formato D"); return; }
    for (uint8_t i = 0; i < 8; i++) {
      uint32_t b;
      if (!leerHex(l + 2 + 2 * i, 2, b)) { error("hex D"); return; }
      fila[i] = b;
    }
    escribirID(fila);
    Serial.println("OK");
    return;
  }

  if (c == 'C') {                       // C aaaaaa bb
    uint32_t dir, val;
    if (n != 2 + 6 + 1 + 2 || !leerHex(l + 2, 6, dir) || !leerHex(l + 9, 2, val)) { error("formato C"); return; }
    if (dir < 0x300000UL || dir > 0x30000DUL) { error("direccion C"); return; }
    escribirConfig(dir, val);
    Serial.println("OK");
    return;
  }

  if (c == 'R') {                       // R aaaaaa nn
    uint32_t dir, cuenta;
    if (n != 2 + 6 + 1 + 2 || !leerHex(l + 2, 6, dir) || !leerHex(l + 9, 2, cuenta)) { error("formato R"); return; }
    if (cuenta < 1 || cuenta > 64) { error("cuenta R"); return; }
    apuntarTabla(dir);
    Serial.print("OK ");
    for (uint8_t i = 0; i < cuenta; i++) imprimirHex8(leerTablaPostInc());
    Serial.println();
    return;
  }

  error("comando desconocido");
}

// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  Serial.println("Programador PIC18F46K80 listo");
}

void loop() {
  static char linea[160];
  static uint8_t n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      linea[n] = 0;
      procesarLinea(linea, n);
      n = 0;
    } else if (n < sizeof(linea) - 1) {
      linea[n++] = c;
    } else {
      n = 0;
      error("linea muy larga");
    }
  }
}
