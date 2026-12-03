# Hardware — PCB del Laboratorio 4

Placa de **una sola cara** (todo el cobre en **B.Cu**, componentes por arriba) para hacer en casa por
planchado. La Black Pill y la ESP32-S3 van **enchufadas** en tiras hembra; el servo, el ST-Link y la
fuente se conectan por headers y bornera. Tamaño: **95 × 90 mm**.

![Vista de montaje](salida/montaje_vista_superior.png)

## Archivos

| ruta | contenido |
|---|---|
| `kicad/LAB4_PCB.kicad_pro` | proyecto KiCad (abrir este) |
| `kicad/LAB4_PCB.kicad_sch` | esquemático (hoja A3) |
| `kicad/LAB4_PCB.kicad_pcb` | PCB ruteada, relleno de GND en B.Cu |
| `kicad/LAB4.kicad_sym`, `kicad/LAB4.pretty/` | símbolos y huellas del proyecto (ya registrados en `sym-lib-table` y `fp-lib-table`) |
| `salida/lista_materiales.csv` | lista de materiales |
| `salida/netlist.csv` | net; componente; pin |
| `salida/cobre_BCu_vista_previa.png` | vista previa del cobre (la impresión final se saca de KiCad) |

## Circuito

| bloque | conexión |
|---|---|
| LED1..LED4 | PB12, PB13, PB14, PB15 → 330 Ω → LED → GND (TIM2: 200 / 700 / 1200 ms y pulsador) |
| LED5 | PB10 → 330 Ω → LED → GND (orden serial) |
| Pulsador SW1 | PA0 → GND (EXTI0, flanco de bajada, pull-up interno) |
| Servo J3 | 1 = PA6 (TIM3_CH1), 2 = +5V, 3 = GND · C4 470 µF junto al conector |
| USART1 J2 | 1 = PA9 TX, 2 = PA10 RX, 3 = GND → puerto virtual del ST-Link (TX ↔ RX cruzados) |
| USART2 | PA2 TX → GPIO18 (RX ESP32) · PA3 RX ← GPIO17 (TX ESP32) |
| Fuente | J1 9 V → D6 1N4007 (polaridad) → C1 100 µF / C2 330 nF → 7805 → C3 100 nF → **+5V** |
| 5 V de los módulos | +5V → D7 1N5819 → pin 5V de la Black Pill · +5V → D8 1N5819 → pin 5V de la ESP32 |

D7 y D8 dejan conectar el USB de cualquiera de los dos módulos (para programar o ver el monitor serie)
sin que ese 5 V regrese a la fuente. Los pines coinciden con `firmware_stm32/LAB4_PROYECTO.ioc`.

## Reglas de diseño

- Una sola capa (B.Cu). F.Cu tiene una zona prohibida para que ni el autorruteador la use.
- Pistas solo a 0°, 45° y 90°; las esquinas rectas se cortaron a 45°.
- Ancho: señal 0,8 mm · 5V_BP 1,0 mm · 5V_ESP 1,2 mm · 9V_IN, VIN y +5V 1,5 mm · GND como relleno de cobre.
- Separación mínima 0,5 mm (0,6 mm en las nets de potencia); relleno de GND a 0,6 mm.
- Pads de 2 mm o más con taladro de 1 mm (bornera 3,2 mm / 1,3 mm); TO-220 con pads ovalados.
- Sin cobre bajo la antena de la ESP32.

## Abrir y revisar en KiCad

1. Abrir `kicad/LAB4_PCB.kicad_pro` (KiCad 8, 9 o 10; si pide convertir el formato, aceptar y guardar).
2. En el editor de PCB presionar **B** para rellenar la zona de GND y luego correr **Inspeccionar → DRC**.
3. En el esquemático correr **Inspeccionar → ERC**.

## Imprimir para planchado

**Archivo → Trazar**: capas **B.Cu** y **Edge.Cuts**, formato PDF, **sin espejo**, escala 1:1, marcas de
taladro pequeñas, en negro. Verificar con una regla que los 95 mm del borde midan 95 mm en el papel.

## Antes de fabricar

1. Medir la separación entre las dos filas de pines de la ESP32-S3 (la huella usa 25,4 mm) y la de la
   Black Pill (15,4 mm). Prueba rápida: imprimir 1:1 y pinchar los módulos en el papel.
2. El 7805 va con la aleta hacia el borde inferior para que el disipador quede afuera de la placa. Con
   el servo moviéndose y la ESP32 en WiFi disipa del orden de 1 a 1,5 W: **usar disipador**.
3. El conector del servo J3 sigue el orden del SG90: señal (naranja), + (rojo), − (café).
