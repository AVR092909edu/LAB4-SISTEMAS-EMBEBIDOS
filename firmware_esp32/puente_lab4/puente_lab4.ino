/*
  puente_lab4.ino - Laboratorio 4 - Puente MQTT <-> UART con ESP32-S3
  -------------------------------------------------------------------
  Placa: ESP32S3 Dev Module (nucleo esp32 de Espressif 3.x). Libreria: PubSubClient.

  Funcion (no interpreta los comandos, solo los transporta):
    MQTT lab4/cmd      -> UART hacia la STM32 (agrega '\n')
    UART desde STM32   -> MQTT lab4/estado    (respuestas "OK ..." / "ERR ...")

  Pines (115200 8N1, 3,3 V, GND comun con la STM32):
    GPIO17 (TX) -> PA3 (USART2 RX de la STM32)
    GPIO18 (RX) <- PA2 (USART2 TX de la STM32)

  Configuracion: secretos.h con WIFI_SSID, WIFI_PASS y MQTT_HOST (IP del PC con el broker).
  Plantilla en secretos_ejemplo.h.
*/
#include <WiFi.h>
#include <PubSubClient.h>

#if __has_include("secretos.h")
#include "secretos.h"
#else
#error "Falta secretos.h: copia secretos_ejemplo.h como secretos.h y llena SSID, clave e IP del broker."
#endif

const uint16_t MQTT_PORT   = 1883;
const char*    MQTT_ID     = "lab4-puente-s3";
const char*    T_CMD       = "lab4/cmd";
const char*    T_ESTADO    = "lab4/estado";
const int      PIN_UART_RX = 18;
const int      PIN_UART_TX = 17;
const uint32_t BAUD_UART   = 115200;
const size_t   MAX_LINEA   = 120;

WiFiClient   red;
PubSubClient mqtt(red);
HardwareSerial& STM = Serial1;

String   lineaUart;
uint32_t tReintento = 0;

// MQTT -> UART
void alRecibir(char* topic, byte* payload, unsigned int len) {
  String linea;
  for (unsigned int i = 0; i < len; i++) {
    char c = (char)payload[i];
    if (c != '\r' && c != '\n') linea += c;
  }
  if (linea.length() == 0) return;
  STM.print(linea);
  STM.print('\n');
  Serial.print(">> ");
  Serial.println(linea);
}

// UART -> MQTT
void leerUart() {
  while (STM.available()) {
    char c = (char)STM.read();
    if (c == '\n') {
      if (lineaUart.length() > 0 && mqtt.connected()) {
        mqtt.publish(T_ESTADO, lineaUart.c_str());
        Serial.print("<< ");
        Serial.println(lineaUart);
      }
      lineaUart = "";
    } else if (c >= 0x20 && c <= 0x7E && lineaUart.length() < MAX_LINEA) {
      lineaUart += c;                    // solo ASCII imprimible ('\r' se ignora)
    }
  }
}

// Reconexion MQTT sin bloquear (el WiFi reconecta solo)
void revisarMqtt() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqtt.connected()) { mqtt.loop(); return; }
  if (millis() - tReintento < 3000) return;
  tReintento = millis();
  Serial.printf("[mqtt] conectando a %s:%u ... ", MQTT_HOST, MQTT_PORT);
  if (mqtt.connect(MQTT_ID)) {
    mqtt.subscribe(T_CMD);
    Serial.println("OK (suscrito a lab4/cmd)");
  } else {
    Serial.printf("fallo, estado=%d\n", mqtt.state());
  }
}

void setup() {
  Serial.begin(115200);
  STM.begin(BAUD_UART, SERIAL_8N1, PIN_UART_RX, PIN_UART_TX);
  delay(300);
  Serial.println("\n=== Lab 4 - puente_lab4 (MQTT <-> UART) ===");
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);              // radio siempre activo: evita que la conexion MQTT se cuelgue
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("[wifi] conectando a '%s' ...\n", WIFI_SSID);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(alRecibir);
  mqtt.setKeepAlive(10);             // senal de vida cada 10 s
  mqtt.setSocketTimeout(2);          // no bloquearse si el broker no responde
  while (STM.available()) STM.read();   // descarta bytes basura al iniciar el UART
}

void loop() {
  static bool wifiAntes = false;
  bool wifiAhora = WiFi.status() == WL_CONNECTED;
  if (wifiAhora && !wifiAntes)
    Serial.printf("[wifi] OK  IP ESP32 = %s\n", WiFi.localIP().toString().c_str());
  wifiAntes = wifiAhora;

  revisarMqtt();
  leerUart();
}
