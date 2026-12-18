# Práctica N.º 7 — Generador de señales con DAC (CVREF), DIP switch y LCD 1602

**Libro:** *Arquitectura de hardware programable – Programación de sistemas embebidos* (Serpa, Chasi, Bueno y Romero, UPS) · Apéndice de prácticas implementadas con PIC18F46K80 (SED I).
**Autor de la práctica:** Cristiam Romero (validada en laboratorio).

Generador de ocho formas de onda con el módulo CVREF como DAC de 5 bits, Timer0 (424 µs por muestra, ~73,7 Hz), filtro RC de 1,59 kHz y seguidor LM358.

## Video de funcionamiento
[https://youtu.be/FfKuYBsKeJ8](https://youtu.be/FfKuYBsKeJ8)

## Contenido de esta carpeta
- `codigo/P7_Generador.X/` — proyecto MPLAB X (`config.h`, `lcd.h`, `lcd.c`, `main.c`).
- `hex/P7_Generador.hex`.
- `resultados/` — fotos del montaje y de la onda senoidal en el osciloscopio.
- `guia.pdf` — guía de laboratorio en formato UPS.

## Plataforma
PIC18F46K80 (PDIP-40) a 5 V, oscilador interno de 16 MHz, MPLAB X + XC8. Grabación LVP con Arduino Nano y Python (ver Práctica N.º 0).
