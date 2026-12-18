# Práctica N.º 6 — Control remoto y telemetría de un motor DC por Bluetooth HC-06

**Libro:** *Arquitectura de hardware programable – Programación de sistemas embebidos* (Serpa, Chasi, Bueno y Romero, UPS) · Apéndice de prácticas implementadas con PIC18F46K80 (SED I).
**Autor de la práctica:** Cristiam Romero (validada en laboratorio).

Control de velocidad y giro del motor por PWM desde el celular vía Bluetooth HC-06, con telemetría de RPM (A3144) y temperatura (LM35) en LCD 1602.

## Video de funcionamiento
[https://youtu.be/sciszp-nYYE](https://youtu.be/sciszp-nYYE)

## Contenido de esta carpeta
- `codigo/P6_BLE.X/` — proyecto MPLAB X.
- `hex/P6_BLE.hex`.
- `guia.pdf` — guía de laboratorio en formato UPS.
- `informe.pdf` — informe completo de la práctica (con fotos y explicación del código).

## Plataforma
PIC18F46K80 (PDIP-40) a 5 V, oscilador interno de 16 MHz, MPLAB X + XC8. Grabación LVP con Arduino Nano y Python (ver Práctica N.º 0).
