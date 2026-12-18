# Práctica N.º 2 — Voltímetro de 0 a 5 V multiplexado y sensores con selector

**Libro:** *Arquitectura de hardware programable – Programación de sistemas embebidos* (Serpa, Chasi, Bueno y Romero, UPS) · Apéndice de prácticas implementadas con PIC18F46K80 (SED I).
**Autor de la práctica:** Cristiam Romero (validada en laboratorio).

ADC de 12 bits, tres displays multiplexados con transistores 2N2222 y Timer0 (1 ms); muestra voltaje (potenciómetro), temperatura (LM35) o luz (LDR) según el microswitch.

## Video de funcionamiento
[https://youtu.be/yf6L53vWrts](https://youtu.be/yf6L53vWrts)

## Contenido de esta carpeta
- `codigo/P2_Volt.X/` — proyecto MPLAB X.
- `hex/P2_Volt.hex`, `hex/P2_VoltP2.hex` — versiones parte 1 y parte 2.
- `guia.pdf` — guía de laboratorio en formato UPS.
- `informe.pdf` — informe completo de la práctica (con fotos y explicación del código).

## Plataforma
PIC18F46K80 (PDIP-40) a 5 V, oscilador interno de 16 MHz, MPLAB X + XC8. Grabación LVP con Arduino Nano y Python (ver Práctica N.º 0).
