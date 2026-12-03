# Laboratorio 4 – Interrupciones en STM32

Sistemas Embebidos · STM32F411CEU6 (Black Pill) · ESP32-S3 · MQTT

## 1. Objetivo

Implementar en un STM32 seis funciones manejadas por interrupciones: tres LEDs que titilan a distintas
velocidades con un mismo timer, un LED que cambia con un pulsador (interrupción por flanco), un LED
que se enciende y apaga por orden serial, y un servomotor cuyo ángulo se fija por PWM mediante órdenes
seriales. Las órdenes llegan por cable (USART1) o por WiFi (MQTT → ESP32-S3 → USART2).

| Ítem de la guía | Implementación | Interrupción |
| --- | --- | --- |
| a) LED1 < 500 ms | LED1 cambia cada 200 ms | TIM2 (update, cada 100 ms) |
| b) LED2 > 500 ms, mismo timer | LED2 cambia cada 700 ms | TIM2 |
| c) LED3 > 1000 ms, mismo timer | LED3 cambia cada 1200 ms | TIM2 |
| d) LED4 con pulsador | Cada pulsación invierte LED4 (antirrebote 200 ms) | EXTI0, flanco de bajada |
| e) LED5 por orden serial | `LED5=1` / `LED5=0` por cable o WiFi | USART1 / USART2 (por byte) |
| f) Actuador por PWM | Servo SG90, `SERVO=0..180` por cable o WiFi; fuente externa 9 V → 7805 | USART1 / USART2 + TIM3 PWM |

## 2. Diagrama de bloques

```
                         ┌──────────────────────── STM32F411CEU6 (HSE 25 MHz → 16 MHz) ───────────────────────┐
  LED1 (PB12) ◄──────────┤ TIM2: interrupción cada 100 ms → LED1 200 ms · LED2 700 ms · LED3 1200 ms          │
  LED2 (PB13) ◄──────────┤                                                                                     │
  LED3 (PB14) ◄──────────┤                                                                                     │
  Pulsador (PA0) ───────►│ EXTI0 (flanco de bajada) → antirrebote 200 ms → invierte LED4 (PB15)               │
  LED4 (PB15) ◄──────────┤                                                                                     │
  LED5 (PB10) ◄──────────┤ procesa_rx(): LED5=1 | LED5=0 | SERVO=0..180  → responde "OK ..." / "ERR ..."       │
  Servo SG90 (PA6) ◄─────┤ TIM3_CH1 PWM 50 Hz, pulso 0,5–2,4 ms                                                │
                         │        ▲ USART1 (PA9/PA10)                         ▲ USART2 (PA2/PA3)               │
                         └────────┼───────────────────────────────────────────┼────────────────────────────────┘
                                  │ 115200 8N1                                │ 115200 8N1
                    ST-Link (puerto serie virtual)                    ESP32-S3 (puente_lab4)
                                  │ USB                                       │ WiFi 2,4 GHz
                                  ▼                                           ▼
                    PC: terminal serie (Hercules)      Broker Mosquitto en el PC (puerto 1883)
                                                                              ▲
                                                       PC: cliente MQTT (MQTTX / mosquitto_pub)
                                                       publica en lab4/cmd, lee lab4/estado

  Alimentación del servo: adaptador 9 V → regulador 7805 → 5 V al servo. GND común con STM32, ESP32 y ST-Link.
```

## 3. Mapa de carpetas

```
LAB4_ENTREGA_FINAL/
├── README.md
├── .gitignore
├── firmware_stm32/          Proyecto STM32CubeMX + CMake (VS Code, extensión STM32Cube)
├── binario_stm32/           Binario final listo para cargar
├── firmware_esp32/
│   └── puente_lab4/         Sketch de Arduino del puente MQTT ↔ UART
├── pc/
│   └── broker_mqtt/         Lanzador y configuración del broker Mosquitto
└── hardware/
    ├── kicad/               Esquemático y PCB de una cara (KiCad)
    └── salida/              Lista de materiales, netlist e imágenes de la placa
```

### firmware_stm32/

| Archivo | Qué hace |
| --- | --- |
| `LAB4_PROYECTO.ioc` | Configuración de STM32CubeMX: pines, reloj, TIM2, TIM3, USART1/2 y prioridades NVIC |
| `Core/Src/main.c` | Programa principal: arranque, lazo principal, interpretación de comandos y callbacks de interrupción |
| `Core/Src/stm32f4xx_it.c` | Manejadores de interrupción (EXTI0, TIM2, USART1, USART2, SysTick) que llaman a la HAL |
| `Core/Src/stm32f4xx_hal_msp.c` | Inicialización de bajo nivel: pines alternos de TIM3 y USART, prioridades NVIC |
| `Core/Src/system_stm32f4xx.c` | Inicialización del sistema de reloj (CMSIS) |
| `Core/Src/syscalls.c`, `sysmem.c` | Soporte mínimo de la biblioteca C (llamadas al sistema y memoria dinámica) |
| `Core/Inc/main.h` | Nombres de pines (`LED1_Pin`, `BTN_Pin`, …) y prototipos |
| `Core/Inc/stm32f4xx_hal_conf.h` | Módulos HAL habilitados y frecuencia del cristal (25 MHz) |
| `Core/Inc/stm32f4xx_it.h` | Prototipos de los manejadores de interrupción |
| `Core/librerias/servos.c/.h` | `SERVO_init()` y `SERVO_ANG()`: ángulo 0–180° → pulso 0,5–2,4 ms en TIM3_CH1 |
| `Core/librerias/uart.c/.h` | `uartx_write()` y `uartx_write_text()`: envío de texto por un USART |
| `Drivers/` | HAL de STM32F4 y CMSIS de ST (necesarios para compilar) |
| `startup_stm32f411xe.s` | Código de arranque y tabla de vectores de interrupción |
| `STM32F411xx_FLASH.ld` | Mapa de memoria (Flash y RAM) para el enlazador |
| `CMakeLists.txt` | Proyecto CMake; compila automáticamente `Core/librerias` y genera `.hex` y `.bin` |
| `CMakePresets.json` | Configuraciones `Debug` y `Release` (generador Ninja) |
| `cmake/gcc-arm-none-eabi.cmake` | Compilador ARM GCC y opciones para Cortex-M4 |
| `cmake/starm-clang.cmake` | Alternativa con el compilador Clang de ST (generado por CubeMX) |
| `cmake/stm32cubemx/CMakeLists.txt` | Lista de fuentes y drivers generada por CubeMX |
| `.mxproject` | Archivo interno de STM32CubeMX |
| `.vscode/`, `.settings/`, `.clangd` | Configuración de VS Code y de la extensión STM32Cube |
| `.gitignore` | Exclusiones generadas por la extensión STM32Cube |

### binario_stm32/

| Archivo | Qué hace |
| --- | --- |
| `LAB4_PROYECTO.hex` | Firmware final en formato Intel HEX (incluye la dirección 0x08000000) |
| `LAB4_PROYECTO.bin` | Mismo firmware en binario plano, para cargar en 0x08000000 |

### firmware_esp32/puente_lab4/

| Archivo | Qué hace |
| --- | --- |
| `puente_lab4.ino` | Se conecta al WiFi y al broker; reenvía `lab4/cmd` → UART y UART → `lab4/estado` |
| `secretos_ejemplo.h` | Plantilla de credenciales (SSID, clave e IP del broker). Se copia como `secretos.h` |

### pc/broker_mqtt/

| Archivo | Qué hace |
| --- | --- |
| `iniciar_broker.bat` | Muestra la IP del PC y lanza Mosquitto con la configuración de esta carpeta |
| `mosquitto_lan.conf` | Escucha en el puerto 1883 en todas las interfaces y permite clientes sin usuario |

### hardware/

Esquemático y PCB de una sola cara (cobre abajo, para planchado) con la Black Pill y la ESP32-S3
enchufadas, los cinco LEDs, el pulsador, el conector del servo, el conector del ST-Link y la fuente
de 9 V con 7805. Detalles, reglas de diseño y cómo imprimir: [`hardware/README.md`](hardware/README.md).

## 4. Requisitos

| Herramienta | Uso |
| --- | --- |
| VS Code + extensión **STM32Cube for VS Code** (incluye CMake, Ninja y ARM GCC) | Compilar el firmware del STM32 |
| STM32CubeMX 6.18 (opcional) | Abrir o regenerar `LAB4_PROYECTO.ioc` |
| STM32CubeProgrammer | Cargar `binario_stm32/LAB4_PROYECTO.hex` |
| ST-Link (con puerto serie virtual) | Programación SWD y USART1 hacia el PC |
| Arduino IDE 2 + núcleo **esp32 de Espressif 3.x** + biblioteca **PubSubClient** | Compilar y cargar el puente del ESP32-S3 |
| Mosquitto 2.x para Windows (en el `PATH`) | Broker MQTT |
| Terminal serie (Hercules u otro) y cliente MQTT (MQTTX o `mosquitto_pub`/`mosquitto_sub`) | Enviar comandos y ver respuestas |

Hardware: Black Pill STM32F411CEU6, ESP32-S3, ST-Link, 5 LEDs con resistencias de 330 Ω, pulsador,
servo SG90, adaptador de 9 V 1 A, regulador 7805 con disipador, condensadores de 0,33 µF, 0,1 µF y
470–1000 µF.

## 5. Compilar, cargar y ejecutar

### 5.1 STM32

**Opción A – cargar el binario incluido (sin compilar).** Con el ST-Link conectado:

```powershell
STM32_Programmer_CLI -c port=SWD -w binario_stm32\LAB4_PROYECTO.hex -v -rst
```

O en STM32CubeProgrammer (interfaz gráfica): *ST-LINK → Connect → Open file → LAB4_PROYECTO.hex → Download*.

**Opción B – compilar desde el código.**

1. En VS Code: *File → Open Folder → `firmware_stm32`*. La extensión STM32Cube configura CMake.
2. Seleccionar el preset **Debug** y pulsar **Build**. Si aparece un error de caché: `Ctrl+Shift+P` → *CMake: Delete Cache and Reconfigure*.
3. Cargar con el botón de ejecución/depuración de la extensión, o con el comando de la opción A usando `firmware_stm32\build\Debug\LAB4_PROYECTO.hex`.

Desde una terminal con CMake, Ninja y `arm-none-eabi-gcc` en el `PATH` (por ejemplo, STM32CubeCLT):

```powershell
cd firmware_stm32
cmake --preset Debug
cmake --build --preset Debug
```

### 5.2 ESP32-S3

1. Crear el archivo de credenciales a partir de la plantilla:
   ```powershell
   Copy-Item firmware_esp32\puente_lab4\secretos_ejemplo.h firmware_esp32\puente_lab4\secretos.h
   ```
2. Editar `secretos.h`: `WIFI_SSID` y `WIFI_PASS` de una red de **2,4 GHz**, y `MQTT_HOST` con la IPv4 del
   PC que ejecuta el broker (`ipconfig`). `secretos.h` está en `.gitignore` y no se sube al repositorio.
3. Abrir `firmware_esp32\puente_lab4\puente_lab4.ino` en Arduino IDE.
   *Herramientas*: placa **ESP32S3 Dev Module**, *USB CDC On Boot* **Enabled**, puerto del ESP32 → **Subir**.
4. Monitor serie a 115200: debe mostrar `[wifi] OK` y `[mqtt] ... OK (suscrito a lab4/cmd)`.

### 5.3 Broker MQTT

Con el PC conectado a la misma red WiFi que el ESP32, doble clic en `pc\broker_mqtt\iniciar_broker.bat`
(o `mosquitto -c pc\broker_mqtt\mosquitto_lan.conf -v`). La primera vez, permitir Mosquitto en el firewall
para *redes privadas*. La ventana debe quedar abierta.

### 5.4 Operación

**Por cable (USART1):** terminal serie en el COM del ST-Link, **115200 8N1**, y enviar `LED5=1`, `LED5=0`,
`SERVO=90`.

**Por WiFi (USART2):**

```powershell
mosquitto_sub -h localhost -t lab4/estado -v
mosquitto_pub -h localhost -t lab4/cmd -m "SERVO=90"
```

En MQTTX: conexión `mqtt://localhost:1883`, suscripción `lab4/#`, publicar en `lab4/cmd` en *Plaintext*
con **Retain desactivado** (un mensaje retenido se reenviaría al ESP32 en cada reconexión).

## 6. Pines, protocolo e interrupciones

### Conexiones

| STM32 | Función | Conectado a |
| --- | --- | --- |
| PB12 / PB13 / PB14 | LED1 / LED2 / LED3 | LED + 330 Ω a GND |
| PB15 | LED4 | LED + 330 Ω a GND |
| PB10 | LED5 | LED + 330 Ω a GND |
| PA0 | Pulsador (EXTI0, pull-up interno) | Pulsador a GND |
| PA6 | TIM3_CH1 (PWM del servo) | Señal (naranja) del SG90 |
| PA9 / PA10 | USART1 TX / RX | RX / TX del puerto serie del ST-Link |
| PA2 / PA3 | USART2 TX / RX | GPIO18 (RX) / GPIO17 (TX) del ESP32-S3 |
| PA13 / PA14 | SWDIO / SWCLK | ST-Link |
| PH0 / PH1 | Cristal HSE de 25 MHz | Cristal de la placa |

Servo: rojo → 5 V del 7805 (entrada 9 V), café → GND. Electrolítico de 470–1000 µF junto al servo.
GND común entre 7805, STM32, ESP32 y ST-Link. El ESP32 se alimenta por su USB.

### Protocolo de comandos

Texto ASCII, igual por USART1 y por MQTT. Un comando termina con `\n` o tras 20 ms sin datos.
La respuesta se envía solo por el canal por el que llegó la orden.

| Comando | Acción | Respuesta |
| --- | --- | --- |
| `LED5=1` / `LED5=0` | Enciende / apaga LED5 | `OK LED5=1` / `OK LED5=0` |
| `SERVO=n` (0–180) | Lleva el servo a *n* grados (valores fuera de rango se limitan) | `OK SERVO=n` |
| otro texto | — | `ERR <texto>` |

Topics MQTT: `lab4/cmd` (órdenes hacia el STM32) y `lab4/estado` (respuestas).

### Reloj, timers e interrupciones

| Recurso | Configuración |
| --- | --- |
| Reloj | HSE 25 MHz → PLL (÷25 ×128 ÷2) = 64 MHz → AHB ÷4 → **HCLK = APB1 = APB2 = 16 MHz** |
| TIM2 | PSC 16000-1, ARR 100-1 → interrupción cada 100 ms |
| TIM3 | PSC 16-1, ARR 20000-1 → PWM de 50 Hz, 1 cuenta = 1 µs |

| Prioridad NVIC (menor = más prioritaria) | Interrupción | Callback en `main.c` |
| --- | --- | --- |
| 1 | USART1, USART2 | `HAL_UART_RxCpltCallback()` guarda cada byte; `HAL_UART_ErrorCallback()` rearma la recepción |
| 2 | EXTI0 | `HAL_GPIO_EXTI_Callback()` invierte LED4 con antirrebote |
| 3 | TIM2 | `HAL_TIM_PeriodElapsedCallback()` cuenta ticks y cambia LED1–LED3 |
| 15 | SysTick | Base de tiempo de `HAL_GetTick()` |

Las interrupciones solo guardan datos o cambian salidas; el lazo principal (`atiende_linea()` →
`procesa_rx()`) interpreta los comandos y responde.

## 7. Resultados

- LED1, LED2 y LED3 titilan a 200, 700 y 1200 ms con un único timer (TIM2).
- Cada pulsación invierte LED4 una sola vez gracias al antirrebote de 200 ms.
- LED5 y el servo responden a órdenes por cable y por MQTT, incluso con ambos canales usados a la vez;
  cada canal recibe solo sus respuestas.
- El servo SG90 recorre 0–180° con pulsos de 0,5–2,4 ms (con 1,0–2,0 ms solo giraba unos 90°).
- La recepción por interrupción de cada byte funciona con adaptadores USB-serie que envían los bytes con
  pausas, caso en que la detección de fin de trama por IDLE fragmentaba los comandos.
- Con el oscilador interno (HSI) aparecían errores en el bit 7 de los datos recibidos al calentarse la
  placa; con el cristal externo (HSE) la comunicación es estable.
- Con el ahorro de energía del WiFi desactivado en el ESP32 (`WiFi.setSleep(false)`), la conexión MQTT
  se mantiene estable.
