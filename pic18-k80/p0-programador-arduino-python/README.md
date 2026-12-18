# Práctica N.º 0 — Entorno de desarrollo y programador LVP con Arduino Nano y Python

**Libro:** *Arquitectura de hardware programable – Programación de sistemas embebidos* (Serpa, Chasi, Bueno y Romero, UPS) · Apéndice de prácticas implementadas con PIC18F46K80 (SED I).
**Autor de la práctica:** Cristiam Romero (validada en laboratorio).

Configurar MPLAB X + XC8, compilar un parpadeo de LED en RB3 y grabar el PIC18F46K80 por programación en bajo voltaje (LVP) usando un Arduino Nano como programador y un script de Python en la PC.

## Video de funcionamiento
[https://youtu.be/8GampKic6Yo](https://youtu.be/8GampKic6Yo)

## Contenido de esta carpeta
- `codigo/P0_Blink.X/` — proyecto MPLAB X del LED de prueba.
- `codigo/programador_pic18f46k80/` — firmware del Arduino Nano que actúa como programador ICSP/LVP.
- `codigo/programar_pic18k80.py` — script de Python (requiere `pyserial`) que envía el `.hex` al Arduino Nano.
- `hex/P0_Blink.hex` — archivo listo para grabar.
- `guia.pdf` — guía de laboratorio en formato UPS.
- `informe.pdf` — informe completo de la práctica (con fotos y explicación del código).

## Grabación
```
python programar_pic18k80.py COM5 hex/P0_Blink.hex   (reemplace COM5 por el puerto del Arduino Nano)
```

## Plataforma
PIC18F46K80 (PDIP-40) a 5 V, oscilador interno de 16 MHz, MPLAB X + XC8. Grabación LVP con Arduino Nano y Python (ver Práctica N.º 0).
