/*
  Puente PC (Monitor Serie IDE) <-> PIC Maestro (con Esclavo REAL conectado).

  CABLEADO (desconecta el pin D4 del Nano; usa el esclavo real en RD7/RC6):
    Nano D3  -> maestro pin 26 (RC7/RX1)
    Nano D2  <- maestro pin 25 (RC6/TX1)
    Nano GND -> GND del circuito
*/
#include <SoftwareSerial.h>

SoftwareSerial pic(2, 3); // RX = D2, TX = D3

uint8_t checksum(const char *cuerpo) {
  uint8_t cs = 0;
  while (*cuerpo) cs ^= (uint8_t)*cuerpo++;
  return cs;
}

void armarTrama(char *buf, size_t n, const char *cuerpo, bool malo) {
  uint8_t cs = checksum(cuerpo);
  if (malo) cs ^= 0xFF;
  snprintf(buf, n, "$%s*%02X\n", cuerpo, (unsigned int)cs);
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(50); // Procesa lo escrito 50 ms despues de soltar las teclas
  pic.begin(9600);

  Serial.println(F("=================================================="));
  Serial.println(F(" PUENTE ACTIVO"));
  Serial.println(F(" Escribe el comando y presiona Enter: PWM,50"));
  Serial.println(F("==================================================\n"));
}

void loop() {
  // 1. Reenviar todo lo que responde el PIC Maestro hacia el Monitor Serie
  static char rxBuf[64];
  static uint8_t rxIdx = 0;

  while (pic.available()) {
    char c = (char)pic.read();
    if (c == '\n') {
      rxBuf[rxIdx] = '\0';
      Serial.print(F("   maestro -> PC: "));
      Serial.println(rxBuf);
      rxIdx = 0;
    } else if (c != '\r' && rxIdx < sizeof(rxBuf) - 1) {
      rxBuf[rxIdx++] = c;
    }
  }

  // 2. Leer entrada desde el Monitor Serie del IDE de Arduino
  if (Serial.available()) {
    String entrada = Serial.readStringUntil('\n');
    entrada.trim(); // Elimina espacios, \r o \n sobrantes

    if (entrada.length() > 0) {
      procesarEntrada(entrada.c_str());
    }
  }
}

void procesarEntrada(const char *entrada) {
  bool forzarError = false;
  const char *cuerpo = entrada;

  // Si empieza con '!', corrompe el checksum
  if (entrada[0] == '!') {
    forzarError = true;
    cuerpo = entrada + 1;
  }

  // Si el usuario pego la trama completa ($PWM,50*3A), la envia tal cual
  char trama[64];
  if (cuerpo[0] == '$') {
    snprintf(trama, sizeof(trama), "%s\n", cuerpo);
  } else {
    armarTrama(trama, sizeof(trama), cuerpo, forzarError);
  }

  Serial.print(F("PC -> maestro: "));
  Serial.print(trama);
  pic.print(trama);
}