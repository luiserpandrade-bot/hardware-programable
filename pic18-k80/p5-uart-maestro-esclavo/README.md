# Práctica N.º 5 — UART maestro–esclavo con tramas y checksum

**Libro:** *Arquitectura de hardware programable – Programación de sistemas embebidos* (Serpa, Chasi, Bueno y Romero, UPS) · Apéndice de prácticas implementadas con PIC18F46K80 (SED I).
**Autor de la práctica:** Cristiam Romero (validada en laboratorio).

Dos PIC18F46K80 a 9600 baudios con recepción por interrupción y protocolo de tramas con checksum; el esclavo controla el motor (L298N) y lee RPM (A3144) y temperatura (LM35).

## Video de funcionamiento
[https://youtu.be/nUqMWVraRAg](https://youtu.be/nUqMWVraRAg)

## Contenido de esta carpeta
- `codigo/P5_Maestro.X/` y `codigo/P5_Esclavo.X/` — proyectos MPLAB X.
- `codigo/P5_Arduino_File.ino` — puente serie con Arduino Nano para enviar tramas al PIC maestro desde el Monitor Serie (pruebas).
- `hex/P5_Maestro.hex`, `hex/P5_Esclavo.hex`.
- `guia.pdf` — guía de laboratorio en formato UPS.
- `informe.pdf` — informe completo de la práctica (con fotos y explicación del código).

## Plataforma
PIC18F46K80 (PDIP-40) a 5 V, oscilador interno de 16 MHz, MPLAB X + XC8. Grabación LVP con Arduino Nano y Python (ver Práctica N.º 0).
