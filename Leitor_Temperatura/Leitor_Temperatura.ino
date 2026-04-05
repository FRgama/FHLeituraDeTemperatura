#include <WiFi.h>
#include <HTTPClient.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// ======== CONFIGURAÇÕES DO SENSOR ========
#define DHTPIN 14
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C LCD(0x27, 16, 2);

int ledPin = 15;

// ======== WIFI ========
const char* ssid = "SEU_WIFI";
const char* password = "SUA_SENHA_WIFI";

// ======== SUPABASE ========
const char* supabaseUrl = "https://abcxyz123xyz.supabase.co/rest/v1/leituras_temperatura";
const char* supabaseKey = "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6Inh2bXhnY3N3eWJ5dmt6dWN4d3d4Iiwicm9sZSI6ImFub24iLCJpYXQiOjE3NzU0MjY1OTYsImV4cCI6MjA5MTAwMjU5Nn0.B-S3lhaw1OQXLqzGDbc4jPR-NwZpfvtW-Xhn8ZWPzHk";

// Nome do dispositivo
String dispositivo = "ESP32_FLEXHEALTH";

void setup() {
  Serial.begin(115200);

  pinMode(ledPin, OUTPUT);

  // Inicializa LCD
  LCD.init();
  LCD.backlight();

  LCD.setCursor(0,0);
  LCD.print("   FLEXHEALTH   ");
  LCD.setCursor(0,1);
  LCD.print(" MONITORAMENTO  ");
  delay(1500);

  LCD.clear();
  LCD.setCursor(0,0);
  LCD.print(" CADEIA DE FRIO ");
  LCD.setCursor(0,1);
  LCD.print("  INICIANDO...  ");
  delay(1500);

  // Inicializa DHT
  dht.begin();

  // Conecta no Wi-Fi
  LCD.clear();
  LCD.setCursor(0,0);
  LCD.print("Conectando WiFi");

  WiFi.begin(ssid, password);
  Serial.print("Conectando ao WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
    LCD.setCursor(0,1);
    LCD.print("Aguarde...      ");
  }

  Serial.println("\nWiFi conectado!");
  LCD.clear();
  LCD.setCursor(0,0);
  LCD.print("WiFi conectado!");
  delay(2000);
  LCD.clear();
}

void loop() {
  float temperature = dht.readTemperature();

  if (!isnan(temperature)) {
    String statusTemp;

    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print("Temp: ");
    LCD.print(temperature, 1);
    LCD.print(" C");

    // Verifica faixa crítica
    if (temperature < 2.0 || temperature > 8.0) {
      digitalWrite(ledPin, HIGH);
      statusTemp = "ALERTA";
      LCD.setCursor(0, 1);
      LCD.print(" ALERTA CRITICO ");
    } else {
      digitalWrite(ledPin, LOW);
      statusTemp = "NORMAL";
      LCD.setCursor(0, 1);
      LCD.print(" STATUS: NORMAL ");
    }

    // Envia para o Supabase
    enviarParaSupabase(temperature, statusTemp);

  } else {
    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print("Erro de leitura");
    LCD.setCursor(0, 1);
    LCD.print("do sensor DHT22");
    digitalWrite(ledPin, LOW);

    Serial.println("Erro ao ler sensor DHT22");
  }

  delay(10000); // envia a cada 10 segundos
}

void enviarParaSupabase(float temperatura, String statusTemp) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;

    http.begin(supabaseUrl);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("apikey", supabaseKey);
    http.addHeader("Authorization", "Bearer " + String(supabaseKey));
    http.addHeader("Prefer", "return=minimal");

    String json = "{";
    json += "\"dispositivo\":\"" + dispositivo + "\",";
    json += "\"temperatura\":" + String(temperatura, 1) + ",";
    json += "\"status\":\"" + statusTemp + "\"";
    json += "}";

    Serial.println("Enviando JSON:");
    Serial.println(json);

    int httpResponseCode = http.POST(json);

    Serial.print("Código HTTP: ");
    Serial.println(httpResponseCode);

    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.println("Resposta:");
      Serial.println(response);
    } else {
      Serial.print("Erro no envio: ");
      Serial.println(http.errorToString(httpResponseCode));
    }

    http.end();
  } else {
    Serial.println("WiFi desconectado!");
  }
}