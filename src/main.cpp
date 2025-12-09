#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include "secrets.h"
#include "core/board_loader.h"
#include "core/relay.h"
#include "core/inputs.h"
#include "core/buzzer.h"
#include "core/aws_iot.h"

// Define device constants
const char* DEVICE_ID = "hub-346570";
const char* DEVICE_TYPE = "SmartHomeHub";

Preferences prefs;
const BoardProfile* currentProfile = nullptr;
AsyncWebServer server(80);
WiFiUDP udp;
bool apMode = false;
volatile bool scanReady = false;
volatile bool scanning = false;
String cachedScan = "[]";
unsigned long lastScan = 0;
unsigned long lastBroadcast = 0;
const int LED_PIN = 2;
SemaphoreHandle_t scanMutex = NULL;

// Timeout constants
const unsigned long WIFI_SCAN_INTERVAL = 15000;
const unsigned long WIFI_CONNECT_TIMEOUT = 7500;
const unsigned long AWS_RECONNECT_INTERVAL = 10000;
const unsigned long BROADCAST_INTERVAL = 5000;
const int DISCOVERY_PORT = 8888;

void blinkLED(int times = 1, int duration = 100) {
  for (int i = 0; i < times; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(duration);
    digitalWrite(LED_PIN, LOW);
    if (i < times - 1) delay(duration);
  }
}

void broadcastDiscovery() {
  if (!WiFi.isConnected() || apMode) return;
  
  String json = "{\"device\":\"Kincony\",\"model\":\"" + String(currentProfile->model) + "\"";
  json += ",\"mac\":\"" + WiFi.macAddress() + "\"";
  json += ",\"ip\":\"" + WiFi.localIP().toString() + "\"";
  json += ",\"hostname\":\"kincony-" + WiFi.macAddress().substring(9) + ".local\"";
  json += ",\"port\":80}";
  
  IPAddress broadcastIP = WiFi.localIP();
  broadcastIP[3] = 255;
  
  udp.beginPacket(broadcastIP, DISCOVERY_PORT);
  udp.write((const uint8_t*)json.c_str(), json.length());
  udp.endPacket();
}

String getPref(const char* key) {
  if (!prefs.begin("device", true)) {
    Serial.println("Failed to open preferences for reading");
    return "";
  }
  String val = prefs.getString(key, "");
  prefs.end();
  return val;
}

void setPref(const char* key, String val) {
  if (!prefs.begin("device", false)) {
    Serial.println("Failed to open preferences for writing");
    return;
  }
  if (val.length() > 500) {
    Serial.println("Value too large for preferences");
    prefs.end();
    return;
  }
  prefs.putString(key, val);
  prefs.end();
}

void handleSerialCommand(String cmd) {
  cmd.trim();
  if (cmd == "ping") {
    Serial.println("pong");
  } else if (cmd == "help") {
    Serial.println("Commands: ping, test, info, status, model <name>, wifi <ssid> <pass>, relay <n> on/off, aws, reset");
  } else if (cmd.startsWith("model ")) {
    setPref("model", cmd.substring(6));
    Serial.println("Saved. Restarting...");
    delay(500);
    ESP.restart();
  } else if (cmd.startsWith("wifi ")) {
    int sp = cmd.indexOf(' ', 5);
    if (sp > 0) {
      setPref("ssid", cmd.substring(5, sp));
      setPref("pass", cmd.substring(sp + 1));
      Serial.println("WiFi saved. Restarting...");
      delay(500);
      ESP.restart();
    }
  } else if (cmd.startsWith("relay ") && currentProfile) {
    String args = cmd.substring(6);
    if (args.startsWith("all ")) {
      bool on = args.endsWith("on");
      for (int i = 0; i < currentProfile->relayCount; i++) relay_set(i, on);
      Serial.println("All " + String(on ? "ON" : "OFF"));
    } else {
      int idx = args.toInt() - 1;
      bool on = args.endsWith("on");
      if (idx >= 0 && idx < currentProfile->relayCount) {
        relay_set(idx, on);
        Serial.println("Relay " + String(idx+1) + " " + String(on ? "ON" : "OFF"));
      }
    }
  } else if (cmd == "status" && currentProfile) {
    for (int i = 0; i < currentProfile->relayCount; i++)
      Serial.printf("Relay %d: %s\n", i+1, relay_get(i) ? "ON" : "OFF");
  } else if (cmd == "info") {
    Serial.println("Model: " + getPref("model"));
    Serial.println("IP: " + WiFi.localIP().toString());
    if (currentProfile) Serial.println("Relays: " + String(currentProfile->relayCount));
  } else if (cmd == "test") {
    Serial.println("\n=== Test ===");
    Serial.println("Serial: OK");
    Serial.println("Model: " + String(currentProfile ? currentProfile->model : "NONE"));
    Serial.println("WiFi: " + String(WiFi.status() == WL_CONNECTED ? "OK" : "NO"));
    Serial.println("IP: " + WiFi.localIP().toString());
    Serial.println("Uptime: " + String(millis()/1000) + "s");
    if (currentProfile) buzzer_beep(50);
  } else if (cmd == "aws") {
    String model = getPref("model");
    model.replace("-", "");
    String deviceId = model + "_" + WiFi.macAddress().substring(9);
    deviceId.replace(":", "");
    Serial.println("=== AWS IoT Status ===");
    Serial.println("Device ID: " + deviceId);
    Serial.println("Endpoint: " + String(AWS_IOT_ENDPOINT));
    Serial.println("Has Certs: " + String(awsIoT.hasCertificates() ? "YES" : "NO"));
    Serial.println("Connected: " + String(awsIoT.isConnected() ? "YES" : "NO"));
    if (awsIoT.isConnected()) {
      Serial.println("Topics:");
      Serial.println("  Control: devices/" + deviceId + "/control");
      Serial.println("  Status:  devices/" + deviceId + "/status");
      Serial.println("  Data:    devices/" + deviceId + "/data");
    }
  } else if (cmd == "reset") {
    if (prefs.begin("device", false)) {
      prefs.clear();
      prefs.end();
    }
    if (prefs.begin("aws", false)) {
      prefs.clear();
      prefs.end();
    }
    if (prefs.begin("relay", false)) {
      prefs.clear();
      prefs.end();
    }
    Serial.println("All preferences cleared");
    delay(500);
    ESP.restart();
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  
  String model = getPref("model");
  if (model == "" || model.length() == 0) {
    model = "KC868-A4";
    setPref("model", model);
    Serial.println("\n=== First boot: defaulting to KC868-A4 ===");
    Serial.println("Use 'model <name>' command to change");
  }
  
  Serial.println("\n=== Kincony " + model + " ===");
  currentProfile = loadProfileByName(model.c_str());
  if (!currentProfile) {
    Serial.println("Failed to load profile, using default");
    currentProfile = defaultProfile();
  }
  Serial.printf("Model: %s (%d relays)\n", currentProfile->model, currentProfile->relayCount);
  relay_init(currentProfile);
  inputs_init(currentProfile);
  buzzer_init(currentProfile);
  buzzer_beep(100);
    
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  blinkLED(3, 200);
  
  scanMutex = xSemaphoreCreateMutex();

  String mac = WiFi.macAddress();
  
  Serial.println("MAC: " + mac);
  Serial.println("Starting AP: Kincony (open network)");
  
  WiFi.mode(WIFI_AP);
  WiFi.softAP("Kincony", "", 1, 0, 4);
  delay(500);
  Serial.println("SoftAP allows 4 simultaneous clients");
  
  Serial.println("AP SSID: " + WiFi.softAPSSID());
  Serial.println("AP IP: " + WiFi.softAPIP().toString());
  apMode = true;
    
    // Start initial WiFi scan
    WiFi.mode(WIFI_AP_STA);
    delay(500);
    scanning = true;
    WiFi.scanNetworks(true);
    Serial.println("Starting initial WiFi scan...");
    
    // Start mDNS
    String hostname = "kincony-" + mac.substring(9);
    hostname.replace(":", "");
    hostname.toLowerCase();
    if (MDNS.begin(hostname.c_str())) {
      MDNS.addService("http", "tcp", 80);
      Serial.println("mDNS: " + hostname + ".local");
    }
    WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info){
      if (xSemaphoreTake(scanMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        if (!scanReady && !scanning) {
          Serial.println("Client connected, starting WiFi scan...");
          if (WiFi.getMode() == WIFI_AP) {
            WiFi.mode(WIFI_AP_STA);
            delay(500);
          }
          scanning = true;
          WiFi.scanNetworks(true);
        }
        xSemaphoreGive(scanMutex);
      }
    }, ARDUINO_EVENT_WIFI_AP_STACONNECTED);
    
    WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info){
      int n = WiFi.scanComplete();
      if (n >= 0 && xSemaphoreTake(scanMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        Serial.println("Scan complete: " + String(n) + " networks");
        String json = "{\"networks\":[";
        for (int i = 0; i < n; i++) {
          if (i > 0) json += ",";
          json += "{\"ssid\":\"" + WiFi.SSID(i) + "\"";
          json += ",\"rssi\":" + String(WiFi.RSSI(i));
          json += ",\"secure\":" + String(WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? "true" : "false");
          json += "}";
        }
        json += "]}";
        cachedScan = json;
        scanReady = true;
        scanning = false;
        lastScan = millis();
        WiFi.scanDelete();
        xSemaphoreGive(scanMutex);
      }
    }, ARDUINO_EVENT_WIFI_SCAN_DONE);
    
    String ssid = getPref("ssid");
    String pass = getPref("pass");
    if (ssid != "") {
      Serial.println("Connecting to saved WiFi: " + ssid);
      WiFi.mode(WIFI_AP_STA);
      WiFi.begin(ssid.c_str(), pass.c_str());
      
      unsigned long startTime = millis();
      while (WiFi.status() != WL_CONNECTED && (millis() - startTime) < WIFI_CONNECT_TIMEOUT) {
        delay(500);
        Serial.print(".");
      }
      Serial.println("");
      
      if (WiFi.status() == WL_CONNECTED) {
        Serial.println("WiFi connected: " + WiFi.localIP().toString());
        WiFi.mode(WIFI_STA);
        apMode = false;
        
        String modelId = model;
        modelId.replace("-", "");
        String deviceId = modelId + "_" + WiFi.macAddress().substring(9);
        deviceId.replace(":", "");
        awsIoT.begin(deviceId, AWS_IOT_ENDPOINT);
        
        if (awsIoT.hasCertificates()) {
          Serial.println("AWS certificates found, connecting...");
          awsIoT.connect();
        } else {
          Serial.println("No AWS certificates, cloud features disabled");
        }
      } else {
        Serial.println("WiFi failed, AP only mode");
        WiFi.mode(WIFI_AP);
        apMode = true;
      }
    } else {
      Serial.println("No WiFi configured");
    }
    
    // Register all endpoints (always available)
    server.on("/relay/all", HTTP_GET, [](AsyncWebServerRequest *request) {
          if (request->hasParam("v")) {
            int v = request->getParam("v")->value().toInt();
            for (int i = 0; i < currentProfile->relayCount; i++) relay_set(i, v == 1);
            if (awsIoT.isConnected()) {
              awsIoT.publishRelayStatus();
            }
            request->send(200, "text/plain", "OK");
          } else {
            request->send(400, "text/plain", "Missing param v");
          }
        });

        server.on("/relay", HTTP_GET, [](AsyncWebServerRequest *request) {
          if (request->hasParam("i") && request->hasParam("v")) {
            int i = request->getParam("i")->value().toInt();
            int v = request->getParam("v")->value().toInt();
            if (i == -1) {
              for (int j = 0; j < currentProfile->relayCount; j++) relay_set(j, v == 1);
            } else if (i >= 0 && i < currentProfile->relayCount) {
              relay_set(i, v == 1);
            } else {
              request->send(400, "text/plain", "Invalid relay index");
              return;
            }
            if (awsIoT.isConnected()) {
              awsIoT.publishRelayStatus();
            }
            request->send(200, "text/plain", "OK");
          } else {
            request->send(400, "text/plain", "Missing params");
          }
        });

        server.on("/status", HTTP_GET, [](AsyncWebServerRequest *request) {
          String json = "{\"device\":\"" + String(currentProfile->model) + "\"";
          json += ",\"relays\":[";
          for (int i = 0; i < currentProfile->relayCount; i++) {
            if (i > 0) json += ",";
            json += relay_get(i) ? "true" : "false";
          }
          json += "],\"inputs\":[";
          for (int i = 0; i < currentProfile->inputCount; i++) {
            if (i > 0) json += ",";
            json += input_read(i) ? "true" : "false";
          }
          json += "]}";
          request->send(200, "application/json", json);
        });

        server.on("/info", HTTP_GET, [](AsyncWebServerRequest *request) {
          String json = "{\"device\":\"" + String(currentProfile->model) + "\"";
          json += ",\"version\":\"1.0.0\"";
          json += "}";
          request->send(200, "application/json", json);
        });

        server.on("/inputs", HTTP_GET, [](AsyncWebServerRequest *request) {
          String json = "{\"inputs\":[";
          for (int i = 0; i < currentProfile->inputCount; i++) {
            if (i > 0) json += ",";
            json += input_read(i) ? "1" : "0";
          }
          json += "]}";
          request->send(200, "application/json", json);
        });

        server.on("/buzzer", HTTP_GET, [](AsyncWebServerRequest *request) {
          if (request->hasParam("on")) {
            int on = request->getParam("on")->value().toInt();
            if (on) buzzer_beep(100);
            request->send(200, "text/plain", "OK");
          } else {
            request->send(400, "text/plain", "Missing param");
          }
        });

        server.on("/reboot", HTTP_POST, [](AsyncWebServerRequest *request) {
          request->send(200, "text/plain", "Rebooting...");
          delay(500);
          ESP.restart();
        });

        server.on("/factory-reset", HTTP_POST, [](AsyncWebServerRequest *request) {
          request->send(200, "text/plain", "Resetting...");
          if (prefs.begin("device", false)) {
            prefs.clear();
            prefs.end();
          }
          if (prefs.begin("aws", false)) {
            prefs.clear();
            prefs.end();
          }
          if (prefs.begin("relay", false)) {
            prefs.clear();
            prefs.end();
          }
          delay(500);
          ESP.restart();
        });

        server.on("/config", HTTP_GET, [](AsyncWebServerRequest *request) {
          String json = "{\"ssid\":\"" + getPref("ssid") + "\"";
          json += ",\"model\":\"" + getPref("model") + "\"";
          json += "}";
          request->send(200, "application/json", json);
        });

        server.on("/ping", HTTP_GET, [](AsyncWebServerRequest *request) {
          request->send(200, "text/plain", "pong");
        });

        server.on("/name", HTTP_GET, [](AsyncWebServerRequest *request) {
          String name = getPref("name");
          if (name == "") name = "Kincony Device";
          request->send(200, "text/plain", name);
        });

        server.on("/name", HTTP_POST, [](AsyncWebServerRequest *request) {
          if (request->hasParam("name", true)) {
            setPref("name", request->getParam("name", true)->value());
            request->send(200, "text/plain", "OK");
          } else {
            request->send(400, "text/plain", "Missing name");
          }
        });

        server.on("/owner", HTTP_GET, [](AsyncWebServerRequest *request) {
          String owner = getPref("owner");
          String json = "{\"owner\":\"" + owner + "\",\"claimed\":" + String(owner != "" ? "true" : "false") + "}";
          request->send(200, "application/json", json);
        });

        server.on("/owner", HTTP_POST, [](AsyncWebServerRequest *request) {
          if (request->hasParam("ownerId", true)) {
            setPref("owner", request->getParam("ownerId", true)->value());
            request->send(200, "text/plain", "OK");
          } else {
            request->send(400, "text/plain", "Missing ownerId");
          }
        });

        server.on("/unclaim", HTTP_POST, [](AsyncWebServerRequest *request) {
          setPref("owner", "");
          request->send(200, "text/plain", "Device unclaimed");
        });

        // AWS IoT Certificate Upload
        server.on("/aws/certificates", HTTP_POST, [](AsyncWebServerRequest *request) {
          if (request->hasParam("deviceCert", true) && 
              request->hasParam("privateKey", true)) {
            
            String deviceCert = request->getParam("deviceCert", true)->value();
            String privateKey = request->getParam("privateKey", true)->value();
            
            if (awsIoT.setCertificates(deviceCert, privateKey, "")) {
              String modelId = getPref("model");
              modelId.replace("-", "");
              String deviceId = modelId + "_" + WiFi.macAddress().substring(9);
              deviceId.replace(":", "");
              
              if (awsIoT.connect()) {
                request->send(200, "application/json", "{\"status\":\"success\",\"message\":\"AWS IoT connected\"}");
              } else {
                request->send(200, "application/json", "{\"status\":\"error\",\"message\":\"Connection failed\"}");
              }
            } else {
              request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid certificates\"}");
            }
          } else {
            request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Missing certificates\"}");
          }
        });

        // AWS IoT Status
        server.on("/aws/status", HTTP_GET, [](AsyncWebServerRequest *request) {
          String modelId = getPref("model");
          modelId.replace("-", "");
          String deviceId = modelId + "_" + WiFi.macAddress().substring(9);
          deviceId.replace(":", "");
          
          String json = "{\"deviceId\":\"" + deviceId + "\"";
          json += ",\"connected\":" + String(awsIoT.isConnected() ? "true" : "false");
          json += ",\"hasCertificates\":" + String(awsIoT.hasCertificates() ? "true" : "false");
          json += ",\"endpoint\":\"" + String(AWS_IOT_ENDPOINT) + "\"";
          json += "}";
          request->send(200, "application/json", json);
        });



        server.on("/control", HTTP_POST, [](AsyncWebServerRequest *request) {}, NULL, 
          [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
            StaticJsonDocument<200> doc;
            DeserializationError error = deserializeJson(doc, (const char*)data, len);
            if (!error) {
              const char* cmd = doc["command"];
              bool value = doc["value"];
              if (cmd && strncmp(cmd, "relay", 5) == 0) {
                int idx = atoi(cmd + 5);
                if (idx >= 0 && idx < currentProfile->relayCount) {
                  relay_set(idx, value);
                  if (awsIoT.isConnected()) awsIoT.publishRelayStatus();
                  request->send(200, "application/json", "{\"status\":\"ok\"}");
                  return;
                }
              }
            }
            request->send(400, "application/json", "{\"status\":\"error\"}");
        });
        
        server.on("/wifi/connect", HTTP_POST, 
          [](AsyncWebServerRequest *request) {
            // Handle form data
            if (request->hasParam("ssid", true) && request->hasParam("password", true)) {
              String ssid = request->getParam("ssid", true)->value();
              String pass = request->getParam("password", true)->value();
              
              Serial.println("[PROVISION] Received WiFi credentials (form data)");
              Serial.println("[PROVISION] SSID: " + ssid);
              
              setPref("ssid", ssid);
              setPref("pass", pass);
              Serial.println("[PROVISION] Credentials saved");
              
              String mac = WiFi.macAddress();
              String hostname = "kincony-" + mac.substring(9);
              hostname.replace(":", "");
              hostname.toLowerCase();
              
              String json = "{\"status\":\"provisioned\"";
              json += ",\"hostname\":\"" + hostname + ".local\"";
              json += ",\"message\":\"Device will connect and restart\"";
              json += "}";
              
              Serial.println("[PROVISION] Sending response: " + json);
              request->send(200, "application/json", json);
              Serial.println("[PROVISION] Restarting in 2 seconds...");
              delay(2000);
              ESP.restart();
            } else {
              request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Missing ssid or password\"}");
            }
          },
          NULL,
          [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
            // Handle JSON body
            StaticJsonDocument<256> doc;
            DeserializationError error = deserializeJson(doc, (const char*)data, len);
            
            if (!error && doc.containsKey("ssid") && doc.containsKey("password")) {
              String ssid = doc["ssid"].as<String>();
              String pass = doc["password"].as<String>();
              
              Serial.println("[PROVISION] Received WiFi credentials");
              Serial.println("[PROVISION] SSID: " + ssid);
              
              setPref("ssid", ssid);
              setPref("pass", pass);
              Serial.println("[PROVISION] Credentials saved");
              
              String mac = WiFi.macAddress();
              String hostname = "kincony-" + mac.substring(9);
              hostname.replace(":", "");
              hostname.toLowerCase();
              
              String json = "{\"status\":\"provisioned\"";
              json += ",\"hostname\":\"" + hostname + ".local\"";
              json += ",\"message\":\"Device will connect and restart\"";
              json += "}";
              
              Serial.println("[PROVISION] Sending response: " + json);
              request->send(200, "application/json", json);
              Serial.println("[PROVISION] Restarting in 2 seconds...");
              delay(2000);
              ESP.restart();
            } else {
              request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid JSON or missing parameters\"}");
            }
          }
        );
        

        
        server.on("/wifi/status", HTTP_GET, [](AsyncWebServerRequest *request) {
          String json;
          if (WiFi.status() == WL_CONNECTED && !apMode) {
            String mac = WiFi.macAddress();
            String hostname = "kincony-" + mac.substring(9);
            hostname.replace(":", "");
            hostname.toLowerCase();
            
            json = "{\"connected\":true";
            json += ",\"ip\":\"" + WiFi.localIP().toString() + "\"";
            json += ",\"ssid\":\"" + WiFi.SSID() + "\"";
            json += ",\"rssi\":" + String(WiFi.RSSI());
            json += ",\"hostname\":\"" + hostname + ".local\"";
            json += ",\"mac\":\"" + mac + "\"";
            json += "}";
          } else {
            json = "{\"connected\":false,\"mode\":\"" + String(apMode ? "ap" : "connecting") + "\"}";
          }
          request->send(200, "application/json", json);
        });
        
        server.on("/wifi/reconfigure", HTTP_POST, [](AsyncWebServerRequest *request) {
          setPref("ssid", "");
          setPref("pass", "");
          request->send(200, "text/plain", "Reconfiguring...");
          delay(100);
          ESP.restart();
        });
        
        server.on("/wifi/connect", HTTP_GET, [](AsyncWebServerRequest *request) {
          if (request->hasParam("ssid")) {
            String ssid = request->getParam("ssid")->value();
            String pass = request->hasParam("password") ? request->getParam("password")->value() : "";
            setPref("ssid", ssid);
            setPref("pass", pass);
            request->send(200, "application/json", "{\"status\":\"connecting\"}");
            delay(100);
            ESP.restart();
          } else {
            request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Missing parameters\"}");
          }
        });
        
        server.on("/wifi/reconfigure", HTTP_GET, [](AsyncWebServerRequest *request) {
          setPref("ssid", "");
          setPref("pass", "");
          request->send(200, "text/plain", "Reconfiguring...");
          delay(100);
          ESP.restart();
        });


      
    // Add CORS to all responses
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "Content-Type");
    
    // Handle OPTIONS preflight for all routes
    server.onNotFound([](AsyncWebServerRequest *request) {
      if (request->method() == HTTP_OPTIONS) {
        request->send(200);
      } else {
        request->send(404, "text/plain", "Not Found");
      }
    });
    

    
    server.on("/discover", HTTP_GET, [](AsyncWebServerRequest *request) {
      String json = "{\"device\":\"Kincony\",\"model\":\"" + String(currentProfile->model) + "\"";
      json += ",\"mac\":\"" + WiFi.macAddress() + "\"";
      json += ",\"ip\":\"" + (apMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString()) + "\"";
      json += ",\"mode\":\"" + String(apMode ? "setup" : "connected") + "\"";
      json += ",\"configured\":" + String(getPref("ssid") != "" ? "true" : "false");
      json += "}";
      request->send(200, "application/json", json);
    });
    
    server.on("/wifi/scan", HTTP_GET, [](AsyncWebServerRequest *request) {
      if (xSemaphoreTake(scanMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        if (scanReady) {
          request->send(200, "application/json", cachedScan);
        } else {
          request->send(200, "application/json", "{\"status\":\"scanning\"}");
        }
        xSemaphoreGive(scanMutex);
      } else {
        request->send(503, "application/json", "{\"status\":\"busy\"}");
      }
    });
    


      
    // Handle OPTIONS for all registered routes
    server.on("/info", HTTP_OPTIONS, [](AsyncWebServerRequest *request){ request->send(200); });
    server.on("/wifi/scan", HTTP_OPTIONS, [](AsyncWebServerRequest *request){ request->send(200); });
    server.on("/wifi/connect", HTTP_OPTIONS, [](AsyncWebServerRequest *request){ request->send(200); });
    server.on("/wifi/status", HTTP_OPTIONS, [](AsyncWebServerRequest *request){ request->send(200); });
    server.on("/discover", HTTP_OPTIONS, [](AsyncWebServerRequest *request){ request->send(200); });
    
  server.begin();
  Serial.println("HTTP server started");
  Serial.println("Ready");
}

void loop() {
  if (Serial.available()) {
    delay(10);
    handleSerialCommand(Serial.readStringUntil('\n'));
  }
  
  // AWS IoT loop
  if (!apMode && WiFi.isConnected()) {
    awsIoT.loop();
    
    // Broadcast discovery beacon
    if (millis() - lastBroadcast > BROADCAST_INTERVAL) {
      broadcastDiscovery();
      lastBroadcast = millis();
    }
  }
  
  // Continue scanning in AP mode
  if (apMode && xSemaphoreTake(scanMutex, 0) == pdTRUE) {
    if (scanReady && !scanning && (millis() - lastScan > WIFI_SCAN_INTERVAL)) {
      scanning = true;
      WiFi.scanNetworks(true);
    }
    xSemaphoreGive(scanMutex);
  }
  
  delay(10);
}
