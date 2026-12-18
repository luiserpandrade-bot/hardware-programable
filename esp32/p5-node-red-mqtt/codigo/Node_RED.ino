#include <WiFi.h>
#include <PubSubClient.h>

// Configuración WiFi
const char* ssid = "TU_RED_WIFI";
const char* password = "TU_CONTRASEÑA";

// Configuración Broker MQTT (Público de pruebas)
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;

// Tópicos MQTT (Cámbialos por algo único para evitar interferencias)
const char* topic_pot = "esp32/proyecto1/potenciometro";
const char* topic_led = "esp32/proyecto1/led";

// Pines
const int PIN_POT = 34;
const int PIN_LED = 2;

WiFiClient espClient;
PubSubClient client(espClient);
unsigned long lastMsg = 0;

void setup_wifi() {
  delay(10);
  Serial.print("Conectando a ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado. IP: ");
  Serial.println(WiFi.localIP());
}

// Función que se ejecuta al recibir mensajes desde Node-RED
void callback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  if (String(topic) == topic_led) {
    if (message == "1" || message == "true" || message == "ON") {
      digitalWrite(PIN_LED, HIGH);
      Serial.println("LED Encendido");
    } else {
      digitalWrite(PIN_LED, LOW);
      Serial.println("LED Apagado");
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Conectando al broker MQTT...");
    String clientId = "ESP32Client-" + String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str())) {
      Serial.println("Conectado");
      client.subscribe(topic_led); // Suscripción al control del LED
    } else {
      Serial.print("Fallo, rc=");
      Serial.print(client.state());
      Serial.println(" reintentando en 5s");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Enviar lectura del potenciómetro cada 500 ms sin bloquear el código
  unsigned long now = millis();
  if (now - lastMsg > 500) {
    lastMsg = now;
    int potValue = analogRead(PIN_POT); // Lectura de 0 a 4095
    
    char msg[10];
    itoa(potValue, msg, 10);
    client.publish(topic_pot, msg);
    Serial.print("Potenciómetro enviado: ");
    Serial.println(msg);
  }
}