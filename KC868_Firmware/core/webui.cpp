// core/webui.cpp
#include "webui.h"
#include <WebServer.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <Preferences.h>

extern void relay_set(uint8_t index, bool on);
extern bool relay_get(uint8_t index);
extern bool input_read(uint8_t index);

static WebServer* server;
static const BoardProfile* profile;
static DNSServer* dnsServer;

void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<style>body{font-family:Arial;margin:20px;background:#f0f0f0}";
  html += ".card{background:white;padding:15px;margin:10px 0;border-radius:8px;box-shadow:0 2px 4px rgba(0,0,0,0.1)}";
  html += "button{padding:10px 20px;margin:5px;border:none;border-radius:4px;cursor:pointer;font-size:14px}";
  html += ".on{background:#4CAF50;color:white}.off{background:#f44336;color:white}</style></head><body>";
  html += "<div class='card'><h2>KinCore " + String(profile->model) + "</h2></div>";
  
  html += "<div class='card'><h3>Relays</h3>";
  for (int i = 0; i < profile->relayCount; i++) {
    html += "<div style='margin:8px 0'><span>Relay " + String(i+1) + ": </span>";
    html += "<button class='on' onclick=\"fetch('/relay?i=" + String(i) + "&v=1')\">ON</button>";
    html += "<button class='off' onclick=\"fetch('/relay?i=" + String(i) + "&v=0')\">OFF</button></div>";
  }
  html += "</div>";
  
  html += "<div class='card'><h3>Inputs</h3>";
  for (int i = 0; i < profile->inputCount; i++) {
    bool state = input_read(i);
    html += "<div>Input " + String(i+1) + ": <span style='color:" + String(state ? "green" : "red") + "'>";
    html += state ? "ACTIVE" : "INACTIVE";
    html += "</span></div>";
  }
  html += "</div></body></html>";
  
  server->send(200, "text/html", html);
}

void handleRelay() {
  if (!server->hasArg("i") || !server->hasArg("v")) {
    server->send(400, "text/plain", "Missing parameters");
    return;
  }
  int idx = server->arg("i").toInt();
  int v = server->arg("v").toInt();
  relay_set(idx, v == 1);
  server->send(200, "text/plain", "OK");
}

void handleCaptiveRoot() {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<style>body{font-family:Arial;max-width:400px;margin:50px auto;padding:20px}";
  html += "input,select,button{width:100%;padding:10px;margin:10px 0;box-sizing:border-box}";
  html += "button{background:#4CAF50;color:white;border:none;cursor:pointer;font-size:16px}</style></head><body>";
  html += "<h2>KinCore Setup</h2><form action='/setup' method='POST'>";
  html += "<label>Board Model:</label><select name='model'>";
  html += "<option value='KC868-A4'>KC868-A4</option>";
  html += "<option value='KC868-A6'>KC868-A6</option>";
  html += "<option value='KC868-A8'>KC868-A8</option>";
  html += "<option value='KC868-A16'>KC868-A16</option>";
  html += "<option value='KC868-A32'>KC868-A32</option></select>";
  html += "<label>WiFi SSID:</label><input name='ssid' required>";
  html += "<label>WiFi Password:</label><input name='pass' type='password'>";
  html += "<button type='submit'>Save & Reboot</button></form></body></html>";
  server->send(200, "text/html", html);
}

void handleSetup() {
  if (!server->hasArg("model") || !server->hasArg("ssid")) {
    server->send(400, "text/plain", "Missing parameters");
    return;
  }
  
  Preferences prefs;
  prefs.begin("device", false);
  prefs.putString("model", server->arg("model"));
  prefs.putString("ssid", server->arg("ssid"));
  prefs.putString("pass", server->arg("pass"));
  prefs.end();
  
  server->send(200, "text/html", "<html><body><h2>Saved! Rebooting...</h2></body></html>");
  delay(2000);
  ESP.restart();
}

void startCaptivePortal() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP("KinCore-Setup");
  
  dnsServer = new DNSServer();
  dnsServer->start(53, "*", WiFi.softAPIP());
  
  server = new WebServer(80);
  server->onNotFound(handleCaptiveRoot);
  server->on("/", handleCaptiveRoot);
  server->on("/setup", HTTP_POST, handleSetup);
  server->begin();
  
  Serial.println("Captive portal started at " + WiFi.softAPIP().toString());
  
  while(true) {
    dnsServer->processNextRequest();
    server->handleClient();
    delay(10);
  }
}

void webui_start(const BoardProfile* p) {
  profile = p;
  server = new WebServer(80);
  server->on("/", handleRoot);
  server->on("/relay", handleRelay);
  server->begin();
  Serial.println("Web UI started");
}

void webui_loop() {
  server->handleClient();
}
