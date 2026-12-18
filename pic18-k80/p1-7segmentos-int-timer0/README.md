# Práctica N.º 1 — Secuencias en 7 segmentos, interrupciones y Timer0

**Libro:** *Arquitectura de hardware programable – Programación de sistemas embebidos* (Serpa, Chasi, Bueno y Romero, UPS) · Apéndice de prácticas implementadas con PIC18F46K80 (SED I).
**Autor de la práctica:** Cristiam Romero (validada en laboratorio).

Tres secuencias en un display de 7 segmentos seleccionadas por microswitch; velocidad ajustable con INT0/INT1 y base de tiempo de 10 ms con Timer0.

## Video de funcionamiento
[https://youtu.be/bnPN3NzFN74](https://youtu.be/bnPN3NzFN74)

## Contenido de esta carpeta
- `codigo/P1_PIC.X/` — proyecto MPLAB X (`#define PARTE 1` o `2`).
- `hex/P1_parte1.hex` — versión con retardos bloqueantes.
- `hex/P1_parte2.hex` — versión con Timer0 e interrupciones.
- `guia.pdf` — guía de laboratorio en formato UPS.
- `informe.pdf` — informe completo de la práctica (con fotos y explicación del código).

## Plataforma
PIC18F46K80 (PDIP-40) a 5 V, oscilador interno de 16 MHz, MPLAB X + XC8. Grabación LVP con Arduino Nano y Python (ver Práctica N.º 0).
