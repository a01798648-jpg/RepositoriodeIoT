#include <WiFi.h>
#include <PubSubClient.h>
#include <math.h>

// Pines del sensor ultrasonico
#define TRIG_PIN 18
#define ECHO_PIN 19

// Pin del termistor 103 (NTC 10k) en G34 (GPIO 34, ADC1: funciona con Wi-Fi activo)
#define THERM_PIN 34

// Umbral de temperatura para detectar fuego (ajusta segun tu prueba)
const float UMBRAL_FUEGO_C = 50.0;

// Parametros del termistor NTC 103 (10k a 25 C)
const float SERIES_RESISTOR = 10000.0;
const float NOMINAL_RES = 10000.0;
const float NOMINAL_TEMP = 25.0;
const float B_COEFFICIENT = 3950.0;
const float ADC_MAX = 4095.0;

// Configuracion Wi-Fi
const char* ssid = "TU_RED_WIFI";          // nombre de tu red Wi-Fi
const char* password = "TU_CONTRASENA";    // contraseña de tu red Wi-Fi

// Configuracion MQTT
const char* mqtt_server = "192.168.137.1";
const int mqtt_port = 1883;
const char* topic_ultrasonic = "ultrasonic";
const char* topic_thermistor = "thermistor";

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastSend = 0;
unsigned long lastMQTTAttempt = 0;


// Conexion a Wi-Fi
void conectarWiFi() {

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);

  Serial.print("Conectando a WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi conectado");

  Serial.print("IP de la ESP32: ");
  Serial.println(WiFi.localIP());
}


// Conexion a MQTT
void conectarMQTT() {

  Serial.println("Conectando a MQTT...");

  if (client.connect("ESP32-Estacion")) {

    Serial.println("MQTT conectado correctamente");

  } else {

    Serial.print("Error MQTT. Codigo: ");
    Serial.println(client.state());
  }
}


// Funcion para medir la distancia de forma constante
float medirDistancia() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duracion = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duracion == 0) {
    return -1;
  }

  float distancia = duracion * 0.0343 / 2.0;

  return distancia;
}


// Funcion para leer temperatura en C del termistor 103 en G34
float medirTemperatura() {

  int lecturaADC = analogRead(THERM_PIN);

  if (lecturaADC <= 0 || lecturaADC >= (int)ADC_MAX) {
    return NAN;
  }

  float resistencia = SERIES_RESISTOR * ((ADC_MAX / (float)lecturaADC) - 1.0);
  float steinhart = resistencia / NOMINAL_RES;
  steinhart = log(steinhart);
  steinhart /= B_COEFFICIENT;
  steinhart += 1.0 / (NOMINAL_TEMP + 273.15);
  steinhart = 1.0 / steinhart;

  return steinhart - 273.15;
}


void setup() {

  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  analogReadResolution(12);

  conectarWiFi();

  client.setServer(mqtt_server, mqtt_port);
  client.setSocketTimeout(2);

  conectarMQTT();
}


void loop() {

  // Mantener la conexion MQTT
  if (WiFi.status() == WL_CONNECTED) {

    if (!client.connected()) {

      if (millis() - lastMQTTAttempt >= 3000) {

        lastMQTTAttempt = millis();

        conectarMQTT();
      }
    }

    client.loop();
  }


  // Señal constante de sensores cada 500 ms
  if (millis() - lastSend >= 500) {

    lastSend = millis();

    float distancia = medirDistancia();
    float temperatura = medirTemperatura();

    // --- Ultrasonico (señal constante de distancia) ---
    if (distancia == -1) {

      Serial.println("[ULTRASONIC] Sin lectura (fuera de rango)");

    } else {

      Serial.print("[ULTRASONIC] Distancia actual: ");
      Serial.print(distancia);
      Serial.println(" cm");

      char mensajeDist[32];
      snprintf(mensajeDist, sizeof(mensajeDist), "%.2f", distancia);

      if (WiFi.status() == WL_CONNECTED && client.connected()) {

        if (client.publish(topic_ultrasonic, mensajeDist)) {

          Serial.print("[MQTT] ");
          Serial.print(topic_ultrasonic);
          Serial.print(" = ");
          Serial.println(mensajeDist);

        } else {

          Serial.println("[MQTT] Error al publicar ultrasonic");
        }

      } else {

        Serial.println("[MQTT] Sin conexion");
      }
    }

    // --- Termistor 103 (estado de fuego / no hay fuego) ---
    if (isnan(temperatura)) {

      Serial.println("[THERMISTOR] Sin lectura");

    } else {

      bool hayFuego = (temperatura >= UMBRAL_FUEGO_C);

      Serial.print("[THERMISTOR] Temp: ");
      Serial.print(temperatura);
      Serial.print(" C -> ");
      Serial.println(hayFuego ? "HAY FUEGO" : "NO HAY FUEGO");

      char mensajeTemp[32];
      snprintf(mensajeTemp, sizeof(mensajeTemp), "%.2f", temperatura);

      if (WiFi.status() == WL_CONNECTED && client.connected()) {

        if (client.publish(topic_thermistor, mensajeTemp)) {

          Serial.print("[MQTT] ");
          Serial.print(topic_thermistor);
          Serial.print(" = ");
          Serial.println(mensajeTemp);
          client.publish("fuego", hayFuego ? "1" : "0");
          Serial.print("[MQTT] fuego = ");
          Serial.println(hayFuego ? "1" : "0");


        } else {

          Serial.println("[MQTT] Error al publicar thermistor");
        }

      } else {

        Serial.println("[MQTT] Sin conexion");
      }
    }
  }
}