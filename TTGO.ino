#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h> // Añadir esta línea para utilizar NTP

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

const char* ssid = "Steven"; // Cambia por tu SSID
const char* password = "1234Steve"; // Cambia por tu contraseña

// Configuración de NTP
const char* ntpServer = "pool.ntp.org"; // Servidor NTP
const long gmtOffset_sec = -18000; // Ajusta según tu zona horaria (GMT-5 para Ecuador)
const int daylightOffset_sec = 0; // Sin horario de verano

// Pin del sensor PIR (integrado)
const int pirPin = 33; // Asegúrate de que este sea el pin correcto para el PIR en tu modelo

void setup() {
  Serial.begin(115200);
  pinMode(pirPin, INPUT);
  
  // Inicializar pantalla OLED
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  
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
  int pirState = digitalRead(pirPin);
  if (pirState == HIGH) {
    // Mostrar mensaje en el OLED
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("Movimiento detectado!");
    display.display();
    
    // Enviar datos a 8n8
    sendTo8n8();
    
    // Esperar un segundo antes de volver a leer
    delay(1000);
  } else {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Esperando...");
    display.display();
  }
}

String sendTo8n8() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    //http.begin("https://xteventexgm.app.n8n.cloud/webhook-test/f3ee08b6-7cc5-4f79-b372-21ae89757d3b"); // Cambia por tu Webhook de 8n8
    http.begin("https://xteventexgm.app.n8n.cloud/webhook/f3ee08b6-7cc5-4f79-b372-21ae89757d3b"); // Cambia por tu Webhook de 8n8
    http.addHeader("Content-Type", "application/json");
    
    // Obtener la hora actual
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
      Serial.println("Error al obtener la hora");
      return "Error al obtener la hora.";
    }

    // Formatear la fecha y hora
    char dateStr[20];
    strftime(dateStr, sizeof(dateStr), "%Y-%m-%d %H:%M:%S", &timeinfo);
    
    String jsonData = "{\"origen\":\"TTGO\",\"sensor\":\"PIR01\",\"presencia\":true,\"zona\":\"Oficina A\",\"fecha\":\"" + String(dateStr) + "\"}";
    
    int httpResponseCode = http.POST(jsonData);
    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.println(httpResponseCode);
      Serial.println(response);
      return "Datos enviados a 8n8 con éxito.";
    } else {
      Serial.print("Error en la conexión: ");
      Serial.println(httpResponseCode);
      return "Error al enviar datos a 8n8. Código de error: " + String(httpResponseCode);
    }
    http.end();
  } else {
    Serial.println("Error de conexión WiFi");
    return "Error de conexión WiFi. No se pudieron enviar los datos a 8n8.";
  }
}
