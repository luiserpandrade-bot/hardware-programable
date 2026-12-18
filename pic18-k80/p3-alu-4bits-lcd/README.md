# Práctica N.º 3 — ALU de 4 bits con DIP switch y LCD 1602

**Libro:** *Arquitectura de hardware programable – Programación de sistemas embebidos* (Serpa, Chasi, Bueno y Romero, UPS) · Apéndice de prácticas implementadas con PIC18F46K80 (SED I).
**Autor de la práctica:** Cristiam Romero (validada en laboratorio).

ALU de 4 bits con 8 operaciones seleccionadas por DIP switch; resultado y banderas C, Z, N, V en una LCD 1602 en modo de 4 bits.

## Video de funcionamiento
[https://youtu.be/qNHpkpuImhk](https://youtu.be/qNHpkpuImhk)

## Contenido de esta carpeta
- `codigo/P3_ALU.X/` — proyecto MPLAB X (`Pines.h`, `Lcd.h`, `Lcd.c`, `main.c`).
- `hex/P3_ALU.hex`.
- `guia.pdf` — guía de laboratorio en formato UPS.
- `informe.pdf` — informe completo de la práctica (con fotos y explicación del código).

## Plataforma
PIC18F46K80 (PDIP-40) a 5 V, oscilador interno de 16 MHz, MPLAB X + XC8. Grabación LVP con Arduino Nano y Python (ver Práctica N.º 0).
