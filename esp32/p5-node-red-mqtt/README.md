# Práctica N.º 5 — Telemetría y control en ESP32 con Node-RED mediante MQTT

**Libro:** *Arquitectura de hardware programable – Programación de sistemas embebidos* (Serpa, Chasi, Bueno y Romero, UPS) · Apéndice de prácticas con ESP32.
**Autor de la práctica:** Cristiam Romero (validada en laboratorio).

El ESP32 publica la lectura de un potenciómetro (GPIO 34) y recibe órdenes para un LED (GPIO 2) a través del broker público `broker.hivemq.com`; un panel de Node-RED (`node-red-dashboard`) muestra el valor y controla el LED.

## Video de funcionamiento
[https://youtu.be/TKiOBwk-AW0](https://youtu.be/TKiOBwk-AW0)

## Contenido de esta carpeta
- `codigo/Node_RED.ino` — sketch del ESP32 (librería `PubSubClient`).
- `guia.pdf` — guía de laboratorio en formato UPS.
- `informe.pdf` — informe completo con la instalación de Node.js y Node-RED.

## Antes de compilar
Escriba el nombre y la clave de su red en `ssid` y `password` dentro del sketch. No publique sus credenciales reales en el repositorio.
