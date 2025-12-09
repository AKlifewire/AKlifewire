#ifndef AWS_IOT_H
#define AWS_IOT_H

#include <WiFiClientSecure.h>
#include <MQTTClient.h>
#include <ArduinoJson.h>

class AWSIoT {
private:
    WiFiClientSecure wifiClient;
    MQTTClient mqttClient;
    String deviceId;
    String iotEndpoint;
    bool connected = false;
    unsigned long lastHeartbeat = 0;
    
    // Certificate storage
    String deviceCert;
    String privateKey;
    String rootCA;
    
    void onMessage(String &topic, String &payload);
    void publishStatus();
    
public:
    AWSIoT();
    bool begin(const String& deviceId, const String& endpoint);
    bool setCertificates(const String& cert, const String& key, const String& ca);
    bool connect();
    void loop();
    bool isConnected();
    void publishRelayStatus();
    void publishDeviceInfo();
    bool hasCertificates();
};

extern AWSIoT awsIoT;

#endif