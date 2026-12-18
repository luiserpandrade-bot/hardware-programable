# FPGA · Práctica 4: Máquina de estados finitos (semáforo, Mealy/Moore)
**Video:** [https://youtu.be/Khv9va7Sa8o](https://youtu.be/Khv9va7Sa8o) · **Guía:** [guia.pdf](guia.pdf) · **Informe de referencia:** [practica.pdf](practica.pdf)

- `codigo/semaforo_revisado/` — **versión vigente** (revisada el 12 nov 2026, es la que aparece en el video): semáforo de cuatro vías (norte, sur, este y oeste) con cuenta regresiva en los displays de 7 segmentos y un botón que resta 5 s o salta de estado; incluye sincronizador, antirrebote y detector de flanco. Proyecto Vivado (`Semaforo.xpr`, `semaforo_dia.vhd`, `main.xdc`) y `bitstream/semaforo_dia.bit` para la Nexys A7-100T.
- `codigo/maquina_estados_semaforo/` — versión anterior (semáforo de dos ejes, sin pulsador, 2025): `main.vhd` y proyecto Vivado; se conserva como referencia. El informe de referencia (`practica.pdf`) y el Apéndice B del libro ya describen la versión vigente.
- `docs/` — fuentes LaTeX de la guía y del informe.
