// core/mqtt.cpp
#include "mqtt.h"
#include <PubSubClient.h>
#include <WiFi.h>
#include <ArduinoJson.h>

static WiFiClient wifiClient;
static PubSubClient* mqttClient;
static const BoardProfile* _profile;

const char* MQTT_SERVER = "your-mqtt-broker.com";
const int MQTT_PORT = 1883;
const char* MQTT_USER = "";
const char* MQTT_PASS = "";

void mqtt_callback(char* topic, byte* payload, unsigned int length) {
  Serial.printf("MQTT message on %s\n", topic);
}

void mqtt_init(const BoardProfile* p) {
  _profile = p;
  mqttClient = new PubSubClient(wifiClient);
  mqttClient->setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient->setCallback(mqtt_callback);
  Serial.println("MQTT initialized");
}

void mqtt_reconnect() {
  if (!mqttClient->connected()) {
    String clientId = "KinCore-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqttClient->connect(clientId.c_str(), MQTT_USER, MQTT_PASS)) {
      Serial.println("MQTT connected");
      mqtt_publish_manifest();
      String topic = "devices/" + clientId + "/control/#";
      mqttClient->subscribe(topic.c_str());
    }
  }
}

void mqtt_loop() {
  if (!mqttClient) return;
  if (!mqttClient->connected()) {
    mqtt_reconnect();
  }
  mqttClient->loop();
}

void mqtt_publish_manifest() {
  if (!mqttClient || !mqttClient->connected()) return;
  
  StaticJsonDocument<512> doc;
  String deviceId = String((uint32_t)ESP.getEfuseMac(), HEX);
  
  doc["deviceId"] = deviceId;
  doc["model"] = _profile->model;
  doc["relays"] = _profile->relayCount;
  doc["inputs"] = _profile->inputCount;
  doc["adcs"] = _profile->adcCount;
  
  JsonArray features = doc.createNestedArray("features");
  if (_profile->hasRS485) features.add("RS485");
  if (_profile->hasEthernet) features.add("Ethernet");
  
  String output;
  serializeJson(doc, output);
  
  String topic = "devices/" + deviceId + "/manifest";
  mqttClient->publish(topic.c_str(), output.c_str(), true);
  Serial.println("Published manifest: " + output);
}
