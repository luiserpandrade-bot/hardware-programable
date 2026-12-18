# FPGA · Práctica 7: Sumador de 3 bits con OLED (ZedBoard)
**Video:** [https://youtu.be/tgFstJWMTKs](https://youtu.be/tgFstJWMTKs) · **Guías:** [guia_zedboard_1.pdf](guia_zedboard_1.pdf), [guia_zedboard_2.pdf](guia_zedboard_2.pdf) · **Informes:** [practica_zedboard_1.pdf](practica_zedboard_1.pdf), [practica_zedboard_2.pdf](practica_zedboard_2.pdf)

- `codigo/zedboard/` — proyecto Vivado de la práctica.
- `codigo/ZedBoard-OLED-master/` — controlador OLED de Michael Mattioli (licencia MIT, 2017), usado como base.

## Versión revisada (12 nov 2026)
`codigo/zedboard_revisado/` contiene el proyecto completo revisado: `Zed_Board.xpr`, las siete fuentes VHDL en `Zed_Board.srcs/sources_1/new/` (`oled_ctrl` como módulo principal, `oled_init`, `oled_ex`, `spi_ctrl`, `delay`, `ascii_rom` y el `adder3` actualizado), las restricciones `main.xdc` y el bitstream listo para cargar en `bitstream/oled_ctrl.bit`. Las rutas del proyecto son relativas, por lo que se abre directamente en Vivado 2023.2 sin volver a agregar archivos.

