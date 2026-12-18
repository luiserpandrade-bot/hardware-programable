# Práctica N.º 4 — Motor DC con PWM, sensor Hall, teclado 4×4 y LCD 1602

**Libro:** *Arquitectura de hardware programable – Programación de sistemas embebidos* (Serpa, Chasi, Bueno y Romero, UPS) · Apéndice de prácticas implementadas con PIC18F46K80 (SED I).
**Autor de la práctica:** Cristiam Romero (validada en laboratorio).

Velocidad y giro de un motor DC con puente H L298N y PWM (CCP2), medición de RPM con sensor Hall A3144 y Timer1, ciclos marcha-paro desde teclado 4×4.

## Video de funcionamiento
[https://youtu.be/FLWasnimUBw](https://youtu.be/FLWasnimUBw)

## Contenido de esta carpeta
- `codigo/P4_Motor.X/` — proyecto MPLAB X (LCD, teclado y `main.c`).
- `hex/P4_Motor.hex`.
- `guia.pdf` — guía de laboratorio en formato UPS.
- `informe.pdf` — informe completo de la práctica (con fotos y explicación del código).

## Plataforma
PIC18F46K80 (PDIP-40) a 5 V, oscilador interno de 16 MHz, MPLAB X + XC8. Grabación LVP con Arduino Nano y Python (ver Práctica N.º 0).
