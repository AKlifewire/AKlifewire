// core/mdns_service.cpp
#include "mdns_service.h"
#include <ESPmDNS.h>
#include <WiFi.h>

static const BoardProfile* _profile;

void mdns_init(const BoardProfile* p) {
  _profile = p;
  
  String deviceId = String((uint32_t)ESP.getEfuseMac(), HEX);
  String hostname = "kincony-" + deviceId;
  
  if (MDNS.begin(hostname.c_str())) {
    MDNS.addService("http", "tcp", 80);
    MDNS.addService("kincony", "tcp", 80);
    MDNS.addServiceTxt("kincony", "tcp", "model", _profile->model);
    MDNS.addServiceTxt("kincony", "tcp", "id", deviceId);
    MDNS.addServiceTxt("kincony", "tcp", "relays", String(_profile->relayCount));
    MDNS.addServiceTxt("kincony", "tcp", "inputs", String(_profile->inputCount));
    
    Serial.println("mDNS started: " + hostname + ".local");
  }
}

void mdns_update() {
  // ESP32 mDNS doesn't need manual update
}
