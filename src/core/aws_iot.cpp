#include "aws_iot.h"
#include "relay.h"
#include "board_loader.h"
#include "../secrets.h"
#include <Preferences.h>

extern const BoardProfile* currentProfile;
extern Preferences prefs;

AWSIoT awsIoT;

// Amazon Root CA 1
const char AWS_ROOT_CA[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDQTCCAimgAwIBAgITBmyfz5m/jAo54vB4ikPmljZbyjANBgkqhkiG9w0BAQsF
ADA5MQswCQYDVQQGEwJVUzEPMA0GA1UEChMGQW1hem9uMRkwFwYDVQQDExBBbWF6
b24gUm9vdCBDQSAxMB4XDTE1MDUyNjAwMDAwMFoXDTM4MDExNzAwMDAwMFowOTEL
MAkGA1UEBhMCVVMxDzANBgNVBAoTBkFtYXpvbjEZMBcGA1UEAxMQQW1hem9uIFJv
b3QgQ0EgMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBALJ4gHHKeNXj
ca9HgFB0fW7Y14h29Jlo91ghYPl0hAEvrAIthtOgQ3pOsqTQNroBvo3bSMgHFzZM
9O6II8c+6zf1tRn4SWiw3te5djgdYZ6k/oI2peVKVuRF4fn9tBb6dNqcmzU5L/qw
IFAGbHrQgLKm+a/sRxmPUDgH3KKHOVj4utWp+UhnMJbulHheb4mjUcAwhmahRWa6
VOujw5H5SNz/0egwLX0tdHA114gk957EWW67c4cX8jJGKLhD+rcdqsq08p8kDi1L
93FcXmn/6pUCyziKrlA4b9v7LWIbxcceVOF34GfID5yHI9Y/QCB/IIDEgEw+OyQm
jgSubJrIqg0CAwEAAaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMC
AYYwHQYDVR0OBBYEFIQYzIU07LwMlJQuCFmcx7IQTgoIMA0GCSqGSIb3DQEBCwUA
A4IBAQCY8jdaQZChGsV2USggNiMOruYou6r4lK5IpDB/G/wkjUu0yKGX9rbxenDI
U5PMCCjjmCXPI6T53iHTfIuJruydjsw2hUwsOBYy7n6Lz4J6+rpmqKyjpfxhPfzd
37SvSG0lzFj0UjLPdc4Hvk9qQlifeGLIkLlU+dHMtqhSVP+qWpHBYuGHo4OujANa
1SPQjAA7c8+aLg2b4nXYp03vdVpn+pFI/r0OobUL86TIwIhmxkA6CoomEKKd4yyg
4VedpbLvbeVdfYKHYYcKoVLYDWjmsjzW0+z0bKWrlUQdV8SLNqBPbprhh6j5sAW2
uQuLH28H1JUL0AwLcgLzJpUa0C8C
-----END CERTIFICATE-----
)EOF";

AWSIoT::AWSIoT() : mqttClient(512) {
    mqttClient.begin("", 8883, wifiClient);
    mqttClient.onMessage([this](String &topic, String &payload) {
        this->onMessage(topic, payload);
    });
}

bool AWSIoT::begin(const String& deviceId, const String& endpoint) {
    this->deviceId = deviceId;
    this->iotEndpoint = endpoint;
    
    // Load certificates from preferences
    if (!prefs.begin("aws", true)) {
        Serial.println("Failed to open AWS preferences");
        return false;
    }
    deviceCert = prefs.getString("cert", "");
    privateKey = prefs.getString("key", "");
    prefs.end();
    
    if (deviceCert.length() > 0 && privateKey.length() > 0) {
        rootCA = String(AWS_ROOT_CA);
        return setCertificates(deviceCert, privateKey, rootCA);
    }
    
    return false;
}

bool AWSIoT::setCertificates(const String& cert, const String& key, const String& ca) {
    deviceCert = cert;
    privateKey = key;
    rootCA = ca;
    
    // Save to preferences
    if (!prefs.begin("aws", false)) {
        Serial.println("Failed to save AWS certificates");
        return false;
    }
    prefs.putString("cert", cert);
    prefs.putString("key", key);
    prefs.end();
    
    wifiClient.setCACert(rootCA.c_str());
    wifiClient.setCertificate(deviceCert.c_str());
    wifiClient.setPrivateKey(privateKey.c_str());
    
    return true;
}

bool AWSIoT::connect() {
    if (!WiFi.isConnected() || !hasCertificates()) {
        return false;
    }
    
    mqttClient.setHost(iotEndpoint.c_str(), 8883);
    
    Serial.println("Connecting to AWS IoT Core...");
    if (mqttClient.connect(deviceId.c_str())) {
        Serial.println("AWS IoT connected!");
        
        // Subscribe to control topic
        String controlTopic = "devices/" + deviceId + "/control";
        mqttClient.subscribe(controlTopic);
        Serial.println("Subscribed to: " + controlTopic);
        
        connected = true;
        publishDeviceInfo();
        publishRelayStatus();
        
        return true;
    } else {
        Serial.println("AWS IoT connection failed");
        return false;
    }
}

void AWSIoT::onMessage(String &topic, String &payload) {
    Serial.println("AWS IoT message: " + topic + " -> " + payload);
    
    DynamicJsonDocument doc(512);
    deserializeJson(doc, payload);
    
    if (topic.endsWith("/control")) {
        if (doc.containsKey("relay")) {
            int relayIndex = doc["relay"];
            bool state = doc["state"];
            
            if (relayIndex >= 0 && relayIndex < currentProfile->relayCount) {
                relay_set(relayIndex, state);
                Serial.printf("AWS: Relay %d -> %s\n", relayIndex + 1, state ? "ON" : "OFF");
                publishRelayStatus();
            }
        } else if (doc.containsKey("allRelays")) {
            bool state = doc["state"];
            for (int i = 0; i < currentProfile->relayCount; i++) {
                relay_set(i, state);
            }
            Serial.printf("AWS: All relays -> %s\n", state ? "ON" : "OFF");
            publishRelayStatus();
        }
    }
}

void AWSIoT::publishStatus() {
    if (!connected) return;
    
    DynamicJsonDocument doc(512);
    doc["deviceId"] = deviceId;
    doc["timestamp"] = millis();
    doc["uptime"] = millis() / 1000;
    doc["freeHeap"] = ESP.getFreeHeap();
    doc["rssi"] = WiFi.RSSI();
    
    String payload;
    serializeJson(doc, payload);
    
    String topic = "devices/" + deviceId + "/status";
    mqttClient.publish(topic, payload);
}

void AWSIoT::publishRelayStatus() {
    if (!connected) return;
    
    DynamicJsonDocument doc(512);
    doc["deviceId"] = deviceId;
    doc["timestamp"] = millis();
    
    JsonArray relays = doc.createNestedArray("relays");
    for (int i = 0; i < currentProfile->relayCount; i++) {
        JsonObject relay = relays.createNestedObject();
        relay["index"] = i;
        relay["state"] = relay_get(i);
    }
    
    String payload;
    serializeJson(doc, payload);
    
    String topic = "devices/" + deviceId + "/data";
    mqttClient.publish(topic, payload);
}

void AWSIoT::publishDeviceInfo() {
    if (!connected) return;
    
    DynamicJsonDocument doc(512);
    doc["deviceId"] = deviceId;
    doc["model"] = currentProfile->model;
    doc["firmware"] = FIRMWARE_VERSION;
    doc["mac"] = WiFi.macAddress();
    doc["ip"] = WiFi.localIP().toString();
    doc["relayCount"] = currentProfile->relayCount;
    doc["inputCount"] = currentProfile->inputCount;
    doc["timestamp"] = millis();
    
    String payload;
    serializeJson(doc, payload);
    
    String topic = "devices/" + deviceId + "/info";
    mqttClient.publish(topic, payload);
}

void AWSIoT::loop() {
    if (connected) {
        mqttClient.loop();
        
        // Heartbeat every 30 seconds
        if (millis() - lastHeartbeat > 30000) {
            publishStatus();
            lastHeartbeat = millis();
        }
        
        if (!mqttClient.connected()) {
            connected = false;
            Serial.println("AWS IoT disconnected");
        }
    } else if (hasCertificates() && WiFi.isConnected()) {
        // Try to reconnect periodically
        static unsigned long lastReconnect = 0;
        if (millis() - lastReconnect > 10000) {
            connect();
            lastReconnect = millis();
        }
    }
}

bool AWSIoT::isConnected() {
    return connected && mqttClient.connected();
}

bool AWSIoT::hasCertificates() {
    return deviceCert.length() > 0 && privateKey.length() > 0;
}