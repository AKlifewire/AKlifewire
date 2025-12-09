// core/webui.cpp
#include "webui.h"
#include <ESPAsyncWebServer.h>
#include <WiFi.h>
#include <Preferences.h>

extern void relay_set(uint8_t index, bool on);
extern bool relay_get(uint8_t index);

static AsyncWebServer* server;
static const BoardProfile* profile;

void handleRoot(AsyncWebServerRequest *request) {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<style>body{font-family:Arial;margin:20px}button{padding:10px;margin:5px;border:none;border-radius:4px;cursor:pointer}";
  html += ".on{background:#4CAF50;color:white}.off{background:#f44336;color:white}</style></head><body>";
  html += "<h2>Kincony " + String(profile->model) + "</h2>";
  for (int i = 0; i < profile->relayCount; i++) {
    html += "<div>Relay " + String(i+1) + ": ";
    html += "<button class='on' onclick=\"fetch('/relay?i=" + String(i) + "&v=1')\">ON</button>";
    html += "<button class='off' onclick=\"fetch('/relay?i=" + String(i) + "&v=0')\">OFF</button></div>";
  }
  html += "</body></html>";
  request->send(200, "text/html", html);
}

void handleRelay(AsyncWebServerRequest *request) {
  if (request->hasParam("i") && request->hasParam("v")) {
    relay_set(request->getParam("i")->value().toInt(), request->getParam("v")->value().toInt() == 1);
    request->send(200, "text/plain", "OK");
  } else {
    request->send(400);
  }
}

void handleStatus(AsyncWebServerRequest *request) {
  String json = "{\"model\":\"" + String(profile->model) + "\",\"relays\":[";
  for (int i = 0; i < profile->relayCount; i++) {
    if (i > 0) json += ",";
    json += relay_get(i) ? "1" : "0";
  }
  json += "]}";
  request->send(200, "application/json", json);
}

void handleProvisionWifi(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
  String body = String((char*)data).substring(0, len);
  int ssidStart = body.indexOf("\"ssid\":\"") + 8;
  int ssidEnd = body.indexOf("\"", ssidStart);
  int passStart = body.indexOf("\"password\":\"") + 12;
  int passEnd = body.indexOf("\"", passStart);
  int modelStart = body.indexOf("\"model\":\"") + 9;
  int modelEnd = body.indexOf("\"", modelStart);
  
  if (ssidStart > 7) {
    Preferences prefs;
    prefs.begin("device", false);
    if (modelStart > 8) prefs.putString("model", body.substring(modelStart, modelEnd));
    prefs.putString("ssid", body.substring(ssidStart, ssidEnd));
    prefs.putString("pass", body.substring(passStart, passEnd));
    prefs.end();
    request->send(200, "application/json", "{\"status\":\"ok\"}");
    delay(500);
    ESP.restart();
  } else {
    request->send(400);
  }
}

void handleDeviceInfo(AsyncWebServerRequest *request) {
  String json = "{\"chipId\":\"" + String((uint32_t)ESP.getEfuseMac(), HEX) + "\",";
  json += "\"mac\":\"" + WiFi.macAddress() + "\",\"setupMode\":true}";
  request->send(200, "application/json", json);
}

void handleScanWifi(AsyncWebServerRequest *request) {
  int n = WiFi.scanNetworks();
  String json = "[";
  for (int i = 0; i < n; i++) {
    if (i > 0) json += ",";
    json += "{\"ssid\":\"" + WiFi.SSID(i) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
  }
  json += "]";
  request->send(200, "application/json", json);
  WiFi.scanDelete();
}

void handleFactoryReset(AsyncWebServerRequest *request) {
  request->send(200, "application/json", "{\"status\":\"ok\"}");
  Preferences prefs;
  prefs.begin("device", false);
  prefs.clear();
  prefs.end();
  delay(500);
  ESP.restart();
}

void startCaptivePortal() {
  server = new AsyncWebServer(80);
  server->on("/device-info", HTTP_GET, handleDeviceInfo);
  server->on("/scan-wifi", HTTP_GET, handleScanWifi);
  server->on("/provision-wifi", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL, handleProvisionWifi);
  server->on("/factory-reset", HTTP_POST, handleFactoryReset);
  server->begin();
}

void webui_start(const BoardProfile* p) {
  profile = p;
  server = new AsyncWebServer(80);
  server->on("/", HTTP_GET, handleRoot);
  server->on("/relay", HTTP_GET, handleRelay);
  server->on("/status", HTTP_GET, handleStatus);
  server->on("/factory-reset", HTTP_POST, handleFactoryReset);
  server->begin();
}

void webui_loop() {}
