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

## 4. Pines, protocolo e interrupciones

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


