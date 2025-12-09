#ifndef SECRETS_H
#define SECRETS_H

// ================== FIRMWARE VERSION ==================
#define FIRMWARE_VERSION "1.5.0"
#define BUILD_TIMESTAMP __DATE__ " " __TIME__

// ================== DEVICE CONFIG ==================
extern const char* DEVICE_ID;
extern const char* DEVICE_TYPE;

// ================== AWS IOT CONFIG ==================
#define AWS_IOT_ENDPOINT "775398469046.iot.us-east-1.amazonaws.com"

// ================== WEB SERVER CONFIG ==================
// Note: HTTPS requires significant memory and self-signed certificates
// For local network use, HTTP is typically sufficient
#define USE_HTTPS false
#define WEB_SERVER_PORT 80

#endif