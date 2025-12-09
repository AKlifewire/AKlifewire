#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include "../core/board_loader.h"
#include "../core/relay.h"
#include "../core/inputs.h"
#include "../core/mqtt.h"
#include "../core/webui.h"
#include "../core/ota.h"

Preferences prefs;

String getStoredModel() {
  prefs.begin("device", true);
  String m = prefs.getString("model", "");
  prefs.end();
  return m;
}

String getStoredSSID() {
  prefs.begin("device", true);
  String s = prefs.getString("ssid", "");
  prefs.end();
  return s;
}

String getStoredPass() {
  prefs.begin("device", true);
  String p = prefs.getString("pass", "");
  prefs.end();
  return p;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  
  String model = getStoredModel();
  if (model == "") {
    Serial.println("No model configured -> starting captive portal");
    startCaptivePortal();
    while(true) delay(1000);
  }

  const BoardProfile* profile = loadProfileByName(model.c_str());
  Serial.printf("Loaded profile %s with %d relays\n", profile->model, profile->relayCount);

  relay_init(profile);
  inputs_init(profile);

  String ssid = getStoredSSID();
  String pass = getStoredPass();
  
  if (ssid != "") {
    WiFi.begin(ssid.c_str(), pass.c_str());
    Serial.print("Connecting to WiFi");
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
      delay(500);
      Serial.print(".");
      attempts++;
    }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("\nWiFi connected: " + WiFi.localIP().toString());
    } else {
      Serial.println("\nWiFi connection failed");
    }
  }

  mqtt_init(profile);
  ota_init(profile);
  webui_start(profile);
  
  Serial.println("System ready");
}

void loop() {
  mqtt_loop();
  ota_loop();
  webui_loop();
  delay(10);
}
