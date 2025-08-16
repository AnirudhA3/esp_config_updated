#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>

const char* configFilePath = "/config.json";
WebServer server(80);
DynamicJsonDocument configDoc(256);

void connectToWiFi() {
  const char* ssid = configDoc["ssid"];
  const char* password = configDoc["password"];

  Serial.print("SSID from config: ");
  Serial.println(ssid ? ssid : "<NULL>");
  Serial.print("Password from config: ");
  Serial.println(password ? password : "<NULL>");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(100);
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");
  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 20) {
    Serial.print(".");
    delay(500);
    retries++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Connected! IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Failed to connect to WiFi.");
  }
}

void loadConfig() {
  File file = SPIFFS.open(configFilePath, "r");
  if (!file) return;
  DeserializationError err = deserializeJson(configDoc, file);
  file.close();
}

void saveConfig() {
  File file = SPIFFS.open(configFilePath, "w");
  if (!file) return;
  serializeJson(configDoc, file);
  file.close();
}

void sendJSON(DynamicJsonDocument& doc) {
  String output;
  serializeJson(doc, output);
  server.send(200, "application/json", output);
}

void handleConfigUpdate() {
  // No validation — directly parse whatever came in
  deserializeJson(configDoc, server.arg("plain"));
  saveConfig();

  DynamicJsonDocument okDoc(128);
  okDoc["status"] = "saved";
  okDoc["ssid"] = configDoc["ssid"];
  okDoc["note"] = "Restart ESP32 to connect with new credentials";
  sendJSON(okDoc);
}

void handleShowConfig() {
  sendJSON(configDoc);
}

void handleRoot() {
  File file = SPIFFS.open("/index.html", "r");
  if (!file) {
    server.send(404, "text/plain", "index.html not found");
    return;
  }
  server.streamFile(file, "text/html");
  file.close();
}

void setup() {
  Serial.begin(115200);

  if (!SPIFFS.begin(true)) {
    Serial.println("SPIFFS mount failed!");
    return;
  }

  loadConfig();
  connectToWiFi();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/updateConfig", HTTP_POST, handleConfigUpdate);
  server.on("/showConfig", HTTP_GET, handleShowConfig);

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}
