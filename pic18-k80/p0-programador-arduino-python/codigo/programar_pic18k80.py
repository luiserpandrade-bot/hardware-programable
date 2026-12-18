#!/usr/bin/env python3
"""
Cliente del programador PIC18F46K80 con Arduino Nano (Fase 2).

Uso:
    python programar_pic18k80.py archivo.hex --puerto COM5
    python programar_pic18k80.py --solo-id --puerto COM5          (solo lee el ID)
    python programar_pic18k80.py archivo.hex --puerto COM5 --solo-verificar

Requiere:  pip install pyserial
Primero hay que cargar en el Nano el sketch programador_pic18f46k80.ino
"""
import argparse
import sys
import time

# Máscara de bits implementados de cada byte de configuración 300000h-30000Dh
# (PIC18F46K80, DS39972B Tabla 5-4, p. 42). Los bits no implementados se leen como 0.
MASCARAS_CFG = [0x5D, 0xDF, 0x7F, 0x7F, 0x00, 0x89, 0x91, 0x00,
                0x0F, 0xC0, 0x0F, 0xE0, 0x0F, 0x40]
NOMBRES_CFG = ["CONFIG1L", "CONFIG1H", "CONFIG2L", "CONFIG2H", "CONFIG3L", "CONFIG3H",
               "CONFIG4L", "CONFIG4H", "CONFIG5L", "CONFIG5H", "CONFIG6L", "CONFIG6H",
               "CONFIG7L", "CONFIG7H"]

TAM_FILA = 64
FIN_CODIGO = 0x10000          # el 18F46K80 tiene 64 KB de memoria de programa
BASE_ID = 0x200000
BASE_CFG = 0x300000
BASE_EEPROM = 0xF00000


class ErrorProgramador(Exception):
    pass


# ---------------------------------------------------------------------------
# Archivo Intel HEX
# ---------------------------------------------------------------------------
def leer_hex(ruta):
    """Devuelve {direccion: byte}. Soporta registros 00, 01, 02 y 04."""
    memoria = {}
    base = 0
    with open(ruta, "r") as f:
        for num, linea in enumerate(f, 1):
            linea = linea.strip()
            if not linea:
                continue
            if linea[0] != ":":
                raise ErrorProgramador(f"{ruta}, linea {num}: no empieza con ':'")
            try:
                datos = bytes.fromhex(linea[1:])
            except ValueError:
                raise ErrorProgramador(f"{ruta}, linea {num}: caracteres no hexadecimales")
            if len(datos) < 5 or len(datos) != datos[0] + 5:
                raise ErrorProgramador(f"{ruta}, linea {num}: longitud incorrecta")
            if sum(datos) & 0xFF != 0:
                raise ErrorProgramador(f"{ruta}, linea {num}: checksum incorrecto")
            n, tipo = datos[0], datos[3]
            direccion = (datos[1] << 8) | datos[2]
            carga = datos[4:4 + n]
            if tipo == 0x00:
                for i, b in enumerate(carga):
                    memoria[base + direccion + i] = b
            elif tipo == 0x01:
                break
            elif tipo == 0x02:
                base = ((carga[0] << 8) | carga[1]) << 4
            elif tipo == 0x04:
                base = ((carga[0] << 8) | carga[1]) << 16
            elif tipo in (0x03, 0x05):
                pass
            else:
                raise ErrorProgramador(f"{ruta}, linea {num}: tipo de registro {tipo:02X} no soportado")
    return memoria


def separar_memoria(memoria):
    codigo, ids, cfg, otros = {}, {}, {}, {}
    for a, b in memoria.items():
        if a < FIN_CODIGO:
            codigo[a] = b
        elif BASE_ID <= a < BASE_ID + 8:
            ids[a - BASE_ID] = b
        elif BASE_CFG <= a < BASE_CFG + 14:
            cfg[a - BASE_CFG] = b
        else:
            otros[a] = b
    return codigo, ids, cfg, otros


def filas_de_codigo(codigo):
    """Agrupa en filas de 64 bytes (relleno 0xFF) y descarta las filas todo 0xFF."""
    filas = {}
    for a, b in codigo.items():
        base = a & ~(TAM_FILA - 1)
        fila = filas.setdefault(base, bytearray([0xFF] * TAM_FILA))
        fila[a - base] = b
    return {b: bytes(f) for b, f in sorted(filas.items()) if any(x != 0xFF for x in f)}


# ---------------------------------------------------------------------------
# Enlace con el Nano
# ---------------------------------------------------------------------------
class Enlace:
    def __init__(self, puerto):
        self.p = puerto

    def comando(self, texto):
        self.p.write((texto + "\n").encode("ascii"))
        self.p.flush()
        resp = self.p.readline().decode("ascii", errors="replace").strip()
        if not resp.startswith("OK"):
            raise ErrorProgramador(f"El Nano respondio a '{texto[:12]}': {resp or '(sin respuesta)'}")
        return resp[2:].strip()

    def ping(self):
        self.p.write(b"P\n")
        self.p.flush()
        for _ in range(6):
            resp = self.p.readline().decode("ascii", errors="replace").strip()
            if resp.startswith("OK"):
                return
        raise ErrorProgramador("El Nano no responde. Revisa el puerto y que tenga cargado el sketch.")


def direccion(a):
    return f"{a:06X}"


# ---------------------------------------------------------------------------
# Proceso de programación
# ---------------------------------------------------------------------------
def comprobar_configuracion(cfg, forzar):
    """Rechaza configuraciones que pueden dejar el chip sin poder reprogramarse."""
    problemas = []
    if 5 in cfg and not cfg[5] & 0x80:
        problemas.append("MCLRE = 0 (pin MCLR deshabilitado): este programador entra por MCLR y no esta "
                         "garantizado que pueda volver a programar el chip")
    if 6 in cfg and not cfg[6] & 0x80:
        problemas.append("DEBUG = 0 (depurador activo, RB6/RB7 reservados): compila en modo Production")
    if 0x0B in cfg and not cfg[0x0B] & 0x20:
        problemas.append("WRTC = 0 (proteccion de escritura de la configuracion)")
    if problemas and not forzar:
        raise ErrorProgramador("Configuracion peligrosa en el .hex:\n  - " + "\n  - ".join(problemas) +
                               "\nSi estas seguro, repite con --forzar")
    for p in problemas:
        print("AVISO (forzado):", p)


def leer_id(enlace):
    resp = enlace.comando("B").split()
    id2, id1 = int(resp[0], 16), int(resp[1], 16)
    print(f"Chip detectado: PIC18F46K80  (DEVID2=0x{id2:02X}, DEVID1=0x{id1:02X}, revision {id1 & 0x1F})")


def programar(enlace, ruta_hex, solo_verificar=False, forzar=False, log=print):
    memoria = leer_hex(ruta_hex)
    codigo, ids, cfg, otros = separar_memoria(memoria)
    if otros:
        log(f"AVISO: {len(otros)} bytes del .hex estan fuera de codigo, ID y configuracion "
            f"(por ejemplo EEPROM de datos) y se ignoran.")
    comprobar_configuracion(cfg, forzar)
    filas = filas_de_codigo(codigo)
    if not filas:
        raise ErrorProgramador("El .hex no contiene codigo.")
    log(f"{ruta_hex}: {sum(len(f) for f in filas.values())} bytes en {len(filas)} filas de 64 bytes, "
        f"{len(cfg)} bytes de configuracion.")

    enlace.ping()
    leer_id(enlace)

    if not solo_verificar:
        log("Borrando el chip...")
        enlace.comando("E")
        log("Escribiendo codigo...")
        for i, (base, datos) in enumerate(filas.items(), 1):
            enlace.comando(f"W {direccion(base)} {datos.hex().upper()}")
            if i % 8 == 0 or i == len(filas):
                log(f"  {i}/{len(filas)} filas")
        if len(ids) > 0:
            idb = bytes(ids.get(i, 0xFF) for i in range(8))
            log("Escribiendo ID...")
            enlace.comando(f"D {idb.hex().upper()}")

    log("Verificando codigo...")
    errores = 0
    for base, esperado in filas.items():
        leido = bytes.fromhex(enlace.comando(f"R {direccion(base)} 40"))
        if leido != esperado:
            errores += 1
            for k in range(TAM_FILA):
                if leido[k] != esperado[k]:
                    log(f"  ERROR en 0x{base + k:05X}: esperado {esperado[k]:02X}, leido {leido[k]:02X}")
                    break
            if errores >= 5:
                break
    if errores:
        raise ErrorProgramador(f"La verificacion del codigo fallo en {errores} fila(s).")
    log("Codigo verificado.")

    if ids:
        leido = bytes.fromhex(enlace.comando(f"R {direccion(BASE_ID)} 08"))
        for i in range(8):
            if i in ids and leido[i] != ids[i]:
                raise ErrorProgramador(f"ID distinto en el byte {i}: esperado {ids[i]:02X}, leido {leido[i]:02X}")
        log("ID verificado.")

    if cfg:
        if not solo_verificar:
            log("Escribiendo bits de configuracion (ultimo paso)...")
            for i in sorted(cfg):
                if MASCARAS_CFG[i] != 0:
                    enlace.comando(f"C {direccion(BASE_CFG + i)} {cfg[i]:02X}")
        leido = bytes.fromhex(enlace.comando(f"R {direccion(BASE_CFG)} 0E"))
        malos = []
        for i in sorted(cfg):
            m = MASCARAS_CFG[i]
            if (leido[i] & m) != (cfg[i] & m):
                malos.append(f"{NOMBRES_CFG[i]}: esperado {cfg[i] & m:02X}, leido {leido[i] & m:02X}")
        if malos:
            raise ErrorProgramador("Configuracion distinta:\n  " + "\n  ".join(malos))
        log("Configuracion verificada.")
    else:
        log("AVISO: el .hex no trae bits de configuracion; el chip queda con los valores de fabrica.")

    enlace.comando("X")
    log("Listo: el chip esta programado y ya esta corriendo su programa.")


# ---------------------------------------------------------------------------
def main():
    ap = argparse.ArgumentParser(description="Programador PIC18F46K80 con Arduino Nano")
    ap.add_argument("hex", nargs="?", help="archivo .hex (Production) generado con MPLAB X")
    ap.add_argument("--puerto", help="puerto serie del Nano, por ejemplo COM5")
    ap.add_argument("--solo-id", action="store_true", help="solo leer el ID del chip")
    ap.add_argument("--solo-verificar", action="store_true", help="comparar el chip con el .hex sin escribir")
    ap.add_argument("--forzar", action="store_true", help="aceptar configuraciones marcadas como peligrosas")
    args = ap.parse_args()

    try:
        import serial
        from serial.tools import list_ports
    except ImportError:
        sys.exit("Falta pyserial. Instalalo con:  pip install pyserial")

    if not args.puerto:
        print("Falta --puerto. Puertos disponibles:")
        for p in list_ports.comports():
            print(f"  {p.device}  {p.description}")
        sys.exit(1)
    if not args.solo_id and not args.hex:
        sys.exit("Indica el archivo .hex (o usa --solo-id).")

    try:
        with serial.Serial(args.puerto, 115200, timeout=8) as puerto:
            time.sleep(2.0)                 # el Nano se reinicia al abrir el puerto
            puerto.reset_input_buffer()
            enlace = Enlace(puerto)
            if args.solo_id:
                enlace.ping()
                leer_id(enlace)
                enlace.comando("X")
            else:
                programar(enlace, args.hex, args.solo_verificar, args.forzar)
    except ErrorProgramador as e:
        sys.exit(f"\nERROR: {e}")
    except serial.SerialException as e:
        sys.exit(f"\nNo se pudo usar el puerto {args.puerto}: {e}")


if __name__ == "__main__":
    main()
