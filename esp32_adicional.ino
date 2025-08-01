#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>
#include <time.h> // Añadir esta línea para utilizar NTP

#define DHTPIN 23 // Pin del DHT
#define DHTTYPE DHT11 // Cambiar a DHT22 si es necesario
#define DOOR_BUTTON_PIN 22 // Pin del botón para simular la puerta
#define PANIC_BUTTON_PIN 21 // Pin del botón de pánico
#define RELAY_FAN_PIN 25 // Pin del relé para el ventilador
#define LED_PIN 18 // Pin del LED

const char* ssid = "Steven"; // Cambia por tu SSID
const char* password = "1234Steve"; // Cambia por tu contraseña

// Configuración de NTP
const char* ntpServer = "pool.ntp.org"; // Servidor NTP
const long gmtOffset_sec = -18000; // Ajusta según tu zona horaria (GMT-5 para Ecuador)
const int daylightOffset_sec = 0; // Sin horario de verano

DHT dht(DHTPIN, DHTTYPE);

unsigned long previousMillis = 0; // Almacena el último tiempo de envío
const long interval = 120000; // Intervalo de 60 segundos

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(DOOR_BUTTON_PIN, INPUT_PULLDOWN);
  pinMode(PANIC_BUTTON_PIN, INPUT_PULLDOWN); // Configura el botón de pánico
  pinMode(RELAY_FAN_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  // Conexión a Wi-Fi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Conectando a WiFi...");
  }
  Serial.println("Conectado a WiFi.");

  // Configurar NTP
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
}

void loop() {
  // Leer temperatura y humedad
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  // Verificar si la lectura falló
  if (isnan(h) || isnan(t)) {
    Serial.println("Error al leer el DHT!");
    return;
  }

  // Activar ventilador si la temperatura es mayor a 28 °C
  if (t > 28.0) {
    digitalWrite(RELAY_FAN_PIN, LOW); // Encender ventilador
    Serial.println("Ventilador encendido" + String(t));
    //delay(500); // Esperar 500 ms para que el relé cambie de estado
  } else {
    digitalWrite(RELAY_FAN_PIN, HIGH); // Apagar ventilador
    Serial.println("Ventilador apagado"+ String(t));   
  }

  // Verificar el estado del botón de la puerta
  if (digitalRead(DOOR_BUTTON_PIN) == HIGH) {
    // Simular apertura de la puerta
    digitalWrite(LED_PIN, HIGH); // Encender LED si está "abierta"
    sendDoorAlert();
  } else {
    digitalWrite(LED_PIN, LOW); // Apagar LED si está "cerrada"
  }

  // Verificar el botón de pánico
  if (digitalRead(PANIC_BUTTON_PIN) == HIGH) {
    sendPanicAlert(); // Enviar alerta de pánico
  }

  // Enviar datos de temperatura y humedad cada 60 segundos
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    sendSensorData(t, h); // Llama a la función para enviar datos de temperatura y humedad
  }

  delay(2000); // Esperar un tiempo antes de la siguiente lectura
}

void sendSensorData(float temperature, float humidity) {
  String jsonData;
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    //http.begin("https://xteventexgm.app.n8n.cloud/webhook-test/f3ee08b6-7cc5-4f79-b372-21ae89757d3b"); // Cambia por tu Webhook de 8n8
    http.begin("https://xteventexgm.app.n8n.cloud/webhook/f3ee08b6-7cc5-4f79-b372-21ae89757d3b"); // Cambia por tu Webhook de 8n8
    http.addHeader("Content-Type", "application/json");

    // Obtener la hora actual
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
      Serial.println("Error al obtener la hora");
      return;
    }

    // Formatear la fecha y hora
    char dateStr[20];
    strftime(dateStr, sizeof(dateStr), "%Y-%m-%d %H:%M:%S", &timeinfo);

     if (temperature > 28.0) {
    jsonData = "{\"origen\":\"ESP32_adicional\",\"Tipo\":\"Ambiente\",\"temperatura\":" + String(temperature) + ",\"humedad\":" + String(humidity) + ",\"zona\":\"Oficina A\",\"Ventilador\":\"Encendido\",\"fecha\":\"" + String(dateStr) + "\"}";
    delay(500); // Esperar 500 ms para que el relé cambie de estado
  } else {
    jsonData = "{\"origen\":\"ESP32_adicional\",\"Tipo\":\"Ambiente\",\"temperatura\":" + String(temperature) + ",\"humedad\":" + String(humidity) + ",\"zona\":\"Oficina A\",\"Ventilador\":\"Apagado\",\"fecha\":\"" + String(dateStr) + "\"}";
  }

    int httpResponseCode = http.POST(jsonData);
    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.println("Datos enviados: " + response);
    } else {
      Serial.print("Error en la conexión: ");
      Serial.println(httpResponseCode);
    }
    http.end();
  } else {
    Serial.println("Error de conexión WiFi");
  }
}

void sendDoorAlert() {
  // Envía notificación sobre la apertura de la puerta
  Serial.println("Puerta abierta! Enviando alerta...");
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    //http.begin("https://xteventexgm.app.n8n.cloud/webhook-test/f3ee08b6-7cc5-4f79-b372-21ae89757d3b"); // Cambia por tu Webhook de 8n8
    http.begin("https://xteventexgm.app.n8n.cloud/webhook/f3ee08b6-7cc5-4f79-b372-21ae89757d3b"); // Cambia por tu Webhook de 8n8
    http.addHeader("Content-Type", "application/json");
    
    // Obtener la hora actual
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
      Serial.println("Error al obtener la hora");
      return;
    }

    // Formatear la fecha y hora
    char dateStr[20];
    strftime(dateStr, sizeof(dateStr), "%Y-%m-%d %H:%M:%S", &timeinfo);
    
    String jsonData = "{\"origen\":\"ESP32_adicional\",\"Tipo\":\"Puerta\",\"estado\":\"abierta\",\"zona\":\"Oficina A\",\"fecha\":\"" + String(dateStr) + "\"}";
    
    int httpResponseCode = http.POST(jsonData);
      if (digitalRead(DOOR_BUTTON_PIN) == LOW) {
    digitalWrite(LED_PIN, LOW); // Apagar LED si está "cerrada"
  } else {
    digitalWrite(LED_PIN, HIGH); // Encender LED si está "abierta"
  }
    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.println("Alerta de puerta enviada: " + response);
    } else {
      Serial.print("Error en la conexión: ");
      Serial.println(httpResponseCode);
    }
    http.end();
  } else {
    Serial.println("Error de conexión WiFi");
  }
}

void sendPanicAlert() {
  // Envía notificación de pánico
  Serial.println("Botón de pánico presionado! Enviando alerta...");
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    //http.begin("https://xteventexgm.app.n8n.cloud/webhook-test/f3ee08b6-7cc5-4f79-b372-21ae89757d3b"); // Cambia por tu Webhook de 8n8
    http.begin("https://xteventexgm.app.n8n.cloud/webhook/f3ee08b6-7cc5-4f79-b372-21ae89757d3b"); // Cambia por tu Webhook de 8n8
    http.addHeader("Content-Type", "application/json");
    
    // Obtener la hora actual
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
      Serial.println("Error al obtener la hora");
      return;
    }

    // Formatear la fecha y hora
    char dateStr[20];
    strftime(dateStr, sizeof(dateStr), "%Y-%m-%d %H:%M:%S", &timeinfo);
    
    String jsonData = "{\"origen\":\"ESP32_adicional\",\"Tipo\":\"Alerta\",\"alerta\":\"Pánico\",\"zona\":\"Oficina A\",\"fecha\":\"" + String(dateStr) + "\"}";
    
    int httpResponseCode = http.POST(jsonData);
    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.println("Alerta de pánico enviada: " + response);
    } else {
      Serial.print("Error en la conexión: ");
      Serial.println(httpResponseCode);
    }
    http.end();
  } else {
    Serial.println("Error de conexión WiFi");
  }
}