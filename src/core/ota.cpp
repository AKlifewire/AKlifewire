// core/ota.cpp
#include "ota.h"
#include <ArduinoOTA.h>
#include <HTTPClient.h>
#include <Update.h>

static const BoardProfile* _profile;

void ota_init(const BoardProfile* p) {
  _profile = p;
  
  ArduinoOTA.setHostname(_profile->model);
  ArduinoOTA.onStart([]() {
    Serial.println("OTA Start");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\nOTA End");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Error[%u]: ", error);
  });
  ArduinoOTA.begin();
  Serial.println("OTA initialized");
}

void ota_loop() {
  ArduinoOTA.handle();
}

void ota_check_and_update(const char* url) {
  HTTPClient http;
  http.begin(url);
  int httpCode = http.GET();
  
  if (httpCode == 200) {
    int contentLength = http.getSize();
    if (contentLength > 0) {
      bool canBegin = Update.begin(contentLength);
      if (canBegin) {
        WiFiClient* stream = http.getStreamPtr();
        size_t written = Update.writeStream(*stream);
        
        if (written == contentLength) {
          Serial.println("Written : " + String(written) + " successfully");
        }
        
        if (Update.end()) {
          if (Update.isFinished()) {
            Serial.println("Update successfully completed. Rebooting.");
            ESP.restart();
          }
        }
      }
    }
  }
  http.end();
}
