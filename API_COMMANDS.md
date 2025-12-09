# KC868-A4 Device API Commands

**Device IP:** `172.20.10.2`

## 📡 Device Information

### Get Device Info
```
GET http://172.20.10.2/info
Response: {"device":"KC868-A4","version":"1.0.0"}
```

### Get Device Status
```
GET http://172.20.10.2/status
Response: {"device":"KC868-A4","relays":[false,false,false,false],"inputs":[false,false,false,false]}
```

### Ping Device
```
GET http://172.20.10.2/ping
Response: pong
```

## 🔌 Relay Control

### Control Single Relay
```
GET http://172.20.10.2/relay?i=0&v=1
Parameters:
  i = relay index (0-3 for KC868-A4)
  v = value (1=ON, 0=OFF)
Response: OK
```

### Control All Relays
```
GET http://172.20.10.2/relay/all?v=1
Parameters:
  v = value (1=ON, 0=OFF)
Response: OK
```

### Examples:
- Turn ON Relay 1: `http://172.20.10.2/relay?i=0&v=1`
- Turn OFF Relay 1: `http://172.20.10.2/relay?i=0&v=0`
- Turn ON Relay 2: `http://172.20.10.2/relay?i=1&v=1`
- Turn ON All: `http://172.20.10.2/relay/all?v=1`
- Turn OFF All: `http://172.20.10.2/relay/all?v=0`

## 📥 Input Status

### Read Inputs
```
GET http://172.20.10.2/inputs
Response: {"inputs":["0","0","0","0"]}
```

## 🔊 Buzzer Control

### Trigger Buzzer
```
GET http://172.20.10.2/buzzer?on=1
Response: OK
```

## 📶 WiFi Management

### Get WiFi Status
```
GET http://172.20.10.2/wifi/status
Response: {"connected":true,"ip":"172.20.10.2","ssid":"iPhone 11 Ak","rssi":-45}
```

### Scan WiFi Networks
```
GET http://172.20.10.2/wifi/scan
Response: {"networks":["Network1","Network2",...]}
```

### Connect to WiFi
```
POST http://172.20.10.2/wifi/connect
Body: ssid=YourWiFi&password=YourPassword
Response: {"status":"connected","ip":"192.168.1.100"}
```

### Reconfigure WiFi
```
POST http://172.20.10.2/wifi/reconfigure
Response: Reconfiguring...
(Device restarts in AP mode)
```

## ⚙️ Configuration

### Get Config
```
GET http://172.20.10.2/config
Response: {"ssid":"iPhone 11 Ak","model":"KC868-A4"}
```

### Get Device Name
```
GET http://172.20.10.2/name
Response: Kincony Device
```

### Set Device Name
```
POST http://172.20.10.2/name
Body: name=MyDevice
Response: OK
```

## 🔄 System Control

### Reboot Device
```
POST http://172.20.10.2/reboot
Response: Rebooting...
```

### Factory Reset
```
POST http://172.20.10.2/factory-reset
Response: Resetting...
(Clears all saved settings)
```

## ☁️ AWS IoT

### Get AWS Status
```
GET http://172.20.10.2/aws/status
Response: {"deviceId":"KC868A4_8A79B8","connected":false,"hasCertificates":false,"endpoint":"775398469046.iot.us-east-1.amazonaws.com"}
```

### Upload AWS Certificates
```
POST http://172.20.10.2/aws/certificates
Body: deviceCert=...&privateKey=...
Response: {"status":"success","message":"AWS IoT connected"}
```

## 🧪 Testing with curl

```bash
# Test device info
curl http://172.20.10.2/info

# Turn ON relay 1
curl "http://172.20.10.2/relay?i=0&v=1"

# Turn OFF relay 1
curl "http://172.20.10.2/relay?i=0&v=0"

# Get status
curl http://172.20.10.2/status

# Test CORS (for web apps)
curl -i -X OPTIONS http://172.20.10.2/info -H "Origin: https://yourapp.com"
```

## 📱 Flutter/Dart Example

```dart
import 'package:http/http.dart' as http;

// Get device info
final response = await http.get(Uri.parse('http://172.20.10.2/info'));

// Control relay
await http.get(Uri.parse('http://172.20.10.2/relay?i=0&v=1'));

// Get status
final status = await http.get(Uri.parse('http://172.20.10.2/status'));
```

## 🌐 CORS Headers

All endpoints include CORS headers for web app compatibility:
```
Access-Control-Allow-Origin: *
Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS
Access-Control-Allow-Headers: Content-Type
```
