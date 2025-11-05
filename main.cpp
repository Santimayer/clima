#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>
#include <TFT_eSPI.h>
#include <DHT.h>
#include <SPI.h>

const char* ssid = "2.4g";
const char* password = "2hft7amCdE";

const char* api_url = "http://api.weatherapi.com/v1/current.json?key=3d6855b66df14c8597a21943253110&q=Tizayuca&aqi=no";

#define DHTPIN    D4
#define DHTTYPE    DHT11
#define LDR_PIN    A0
#define TFT_LED_PIN  D3

TFT_eSPI tft = TFT_eSPI();
DHT   dht(DHTPIN, DHTTYPE);

unsigned long lastWeatherUpdate = 0;
unsigned long lastSensorUpdate = 0;
unsigned long lastBrightnessUpdate = 0;

const long weatherInterval = 900000;
const long sensorInterval = 2000;
const long brightnessInterval = 500;

float currentBrightness = 512.0;
int  targetBrightness = 512;
const float smoothingFactor = 0.05;

unsigned long lastSmoothUpdate = 0;
const long smoothInterval = 20;


void setup() {
 Serial.begin(115200);

 pinMode(TFT_LED_PIN, OUTPUT);
 analogWrite(TFT_LED_PIN, (int)currentBrightness);

 tft.init();
 tft.setRotation(1);
 tft.fillScreen(TFT_BLACK);
 tft.setTextSize(1);
 tft.setTextColor(TFT_DARKGREY);
 tft.setCursor(0, 0);
 tft.println("Conectando a WiFi...");

 WiFi.begin(ssid, password);
 Serial.print("Conectando");
 while (WiFi.status() != WL_CONNECTED) {
  delay(500);
  Serial.print(".");
  tft.print(".");
 }
 Serial.println("\n¡Conectado!");
 tft.println("¡Conectado!");
 delay(1000);

 dht.begin();
 
 drawTemplate();

 getWeatherData();
 getLocalSensorData();
 updateTargetBrightness();
}

void loop() {
 unsigned long currentTime = millis();

 if (currentTime - lastWeatherUpdate > weatherInterval) {
  getWeatherData();
  lastWeatherUpdate = currentTime;
 }

 if (currentTime - lastSensorUpdate > sensorInterval) {
  getLocalSensorData();
  lastSensorUpdate = currentTime;
 }

 if (currentTime - lastBrightnessUpdate > brightnessInterval) {
  updateTargetBrightness(); 
  lastBrightnessUpdate = currentTime;
 }

 if (currentTime - lastSmoothUpdate > smoothInterval) {
  smoothBrightness();
  lastSmoothUpdate = currentTime;
 }
}

void drawTemplate() {
 tft.fillScreen(TFT_WHITE);
 
 tft.setTextSize(2);
 tft.setTextColor(TFT_BLACK);
 tft.setCursor(5, 15); tft.print("Ciudad:");
 
 tft.setTextSize(1);
 tft.setCursor(5, 45); tft.print("Clima:");
 tft.setCursor(5, 65); tft.print("Temp Ext:");
 tft.setCursor(5, 85); tft.print("Hora:");

 tft.drawFastHLine(0, 110, tft.width(), TFT_DARKGREY);
 tft.setTextSize(1);
 tft.setCursor(5, 120); tft.print("Temp Local:");
 tft.setCursor(5, 135); tft.print("Hum. Local:");
 tft.setCursor(5, 150); tft.print("Luz (LDR):");
}

void getLocalSensorData() {
 float h = dht.readHumidity();
 float t = dht.readTemperature();

 if (isnan(t) || isnan(h)) {
  Serial.println("Error leyendo DHT");
  return;
 }
 
 Serial.print("Temp Local: "); Serial.print(t);
 Serial.print(" Hum Local: "); Serial.println(h);

 tft.setTextSize(1);
 
 tft.setTextColor(TFT_GREEN, TFT_WHITE);
 tft.fillRect(80, 120, 80, 10, TFT_WHITE);
 tft.setCursor(80, 120);
 tft.print(t, 1);
 tft.print(" C");

 tft.setTextColor(TFT_CYAN, TFT_WHITE);
 tft.fillRect(80, 135, 80, 10, TFT_WHITE);
 tft.setCursor(80, 135);
 tft.print(h, 0);
 tft.print(" %");
}

void updateTargetBrightness() {
 int valorLuz = analogRead(LDR_PIN);
 
 targetBrightness = map(valorLuz, 0, 1023, 20, 1023);

 Serial.print("LDR: "); Serial.print(valorLuz);
 Serial.print(" -> Target: "); Serial.println(targetBrightness);

 tft.setTextSize(1);
 tft.setTextColor(TFT_DARKGREY, TFT_WHITE);
 tft.fillRect(80, 150, 80, 10, TFT_WHITE);
 tft.setCursor(80, 150);
 tft.print(valorLuz);
}

void smoothBrightness() {
 if (abs((int)currentBrightness - targetBrightness) > 1) {
  
  currentBrightness = (targetBrightness * smoothingFactor) + (currentBrightness * (1.0 - smoothingFactor));

  analogWrite(TFT_LED_PIN, (int)currentBrightness);
 }
}

void getWeatherData() {
 if (WiFi.status() == WL_CONNECTED) {
  
  WiFiClient client;
  HTTPClient http;

  Serial.println("Haciendo solicitud API...");
  http.begin(client, api_url);
  int httpCode = http.GET();

  if (httpCode > 0) {
   if (httpCode == HTTP_CODE_OK) {
    String payload = http.getString();
    
    DynamicJsonDocument doc(2048);
    DeserializationError error = deserializeJson(doc, payload);

    if (error) {
     Serial.print("deserializeJson() falló: ");
     Serial.println(error.c_str());
     return;
    }

    const char* name = doc["location"]["name"];
    const char* condition_text = doc["current"]["condition"]["text"];
    float temp_c = doc["current"]["temp_c"];
    const char* localtime_str = doc["location"]["localtime"];

    String time_str = String(localtime_str);
    String hora = time_str.substring(11);

    tft.setTextSize(2);
    tft.setTextColor(TFT_BLACK, TFT_WHITE);
F   tft.fillRect(80, 15, tft.width() - 85, 18, TFT_WHITE);
    tft.setCursor(80, 15);
    tft.print(name);

    tft.setTextSize(1);
    tft.setTextColor(TFT_DARKGREY, TFT_WHITE);
    tft.fillRect(80, 45, tft.width() - 85, 10, TFT_WHITE);
    tft.setCursor(80, 45);
 S    tft.print(condition_text);

    tft.setTextColor(TFT_ORANGE, TFT_WHITE);
    tft.fillRect(80, 65, tft.width() - 85, 10, TFT_WHITE);
    tft.setCursor(80, 65);
    tft.print(temp_c, 1);
    tft.print(" C");

    tft.setTextColor(TFT_BLACK, TFT_WHITE);
    tft.fillRect(80, 85, tft.width() - 85, 10, TFT_WHITE);
    tft.setCursor(80, 85);
    tft.print(hora);

   } else {
    Serial.printf("Error en solicitud HTTP: %d\n", httpCode);
   }
  } else {
   Serial.println("Error de conexión a la API");
  }
  http.end();
 } else {
  Serial.println("WiFi desconectado");
 }
}