# Cloud Integration Guide

## Device Manifest Flow

### 1. Device Publishes Manifest

On boot, device publishes to MQTT topic:
```
devices/{deviceId}/manifest
```

Payload:
```json
{
  "deviceId": "abc123",
  "model": "KC868-A8",
  "relays": 8,
  "inputs": 8,
  "adcs": 4,
  "features": ["RS485", "Ethernet"]
}
```

### 2. Lambda Processes Manifest

AWS IoT Rule triggers Lambda `SmartHome-dev-generate-ui-json`:

```javascript
exports.handler = async (event) => {
  const manifest = JSON.parse(event.body);
  
  // Load board schema from S3 or DynamoDB
  const boardSchema = await loadBoardSchema(manifest.model);
  
  // Generate UI JSON
  const uiJson = {
    deviceId: manifest.deviceId,
    model: manifest.model,
    sections: [
      {
        type: "relays",
        title: "Relays",
        count: manifest.relays,
        controls: generateRelayControls(manifest.relays)
      },
      {
        type: "inputs",
        title: "Inputs",
        count: manifest.inputs,
        sensors: generateInputSensors(manifest.inputs)
      }
    ]
  };
  
  // Store in S3 or return via AppSync
  await storeUIJson(manifest.deviceId, uiJson);
  
  return { statusCode: 200, body: JSON.stringify(uiJson) };
};
```

### 3. Flutter App Fetches UI JSON

GraphQL query:
```graphql
query GetDeviceUI($deviceId: ID!) {
  getDevice(id: $deviceId) {
    id
    model
    uiJson
  }
}
```

### 4. Flutter Renders Dynamic UI

```dart
class DeviceScreen extends StatelessWidget {
  final DeviceUIJson uiJson;
  
  @override
  Widget build(BuildContext context) {
    return ListView(
      children: uiJson.sections.map((section) {
        if (section.type == 'relays') {
          return RelaySection(section);
        } else if (section.type == 'inputs') {
          return InputSection(section);
        }
      }).toList(),
    );
  }
}
```

## Board Schema Storage

Store board profiles in DynamoDB or S3 for Lambda access:

### DynamoDB Table: `BoardProfiles`

```json
{
  "model": "KC868-A8",
  "relays": 8,
  "relayLabels": ["Light 1", "Light 2", "Fan", "Pump", ...],
  "inputs": 8,
  "inputLabels": ["Door", "Window", "Motion", ...],
  "features": ["RS485", "Ethernet"],
  "uiTemplate": "standard-relay-input"
}
```

### S3 Structure

```
s3://your-bucket/board-profiles/
  KC868-A4.json
  KC868-A6.json
  KC868-A8.json
  KC868-A16.json
  KC868-A32.json
```

## MQTT Topics

### Device → Cloud

- `devices/{deviceId}/manifest` - Device capabilities (retained)
- `devices/{deviceId}/state` - Current relay/input states
- `devices/{deviceId}/telemetry` - Sensor readings

### Cloud → Device

- `devices/{deviceId}/control/relay/{index}` - Relay commands
- `devices/{deviceId}/control/config` - Configuration updates
- `devices/{deviceId}/ota` - OTA update instructions

## AWS IoT Jobs for OTA

Create IoT Job for firmware update:

```json
{
  "operation": "firmware_update",
  "files": [
    {
      "fileName": "firmware.bin",
      "fileVersion": "1.2.0",
      "fileSource": {
        "url": "https://s3.amazonaws.com/bucket/firmware-v1.2.0.bin"
      }
    }
  ]
}
```

Device subscribes to:
```
$aws/things/{deviceId}/jobs/notify
```

## Security

### Device Certificates

Generate per-device certificates:
```bash
aws iot create-keys-and-certificate \
  --set-as-active \
  --certificate-pem-outfile device.cert.pem \
  --public-key-outfile device.public.key \
  --private-key-outfile device.private.key
```

### Policy

Attach policy to certificate:
```json
{
  "Version": "2012-10-17",
  "Statement": [
    {
      "Effect": "Allow",
      "Action": ["iot:Connect"],
      "Resource": ["arn:aws:iot:region:account:client/${iot:ClientId}"]
    },
    {
      "Effect": "Allow",
      "Action": ["iot:Publish"],
      "Resource": ["arn:aws:iot:region:account:topic/devices/${iot:ClientId}/*"]
    },
    {
      "Effect": "Allow",
      "Action": ["iot:Subscribe", "iot:Receive"],
      "Resource": ["arn:aws:iot:region:account:topicfilter/devices/${iot:ClientId}/*"]
    }
  ]
}
```

## Testing

### 1. Test Manifest Publishing

```bash
mosquitto_sub -h your-broker.com -t "devices/+/manifest" -v
```

### 2. Test Control Commands

```bash
mosquitto_pub -h your-broker.com \
  -t "devices/abc123/control/relay/0" \
  -m '{"state": "on"}'
```

### 3. Simulate Lambda

```bash
aws lambda invoke \
  --function-name SmartHome-dev-generate-ui-json \
  --payload '{"deviceId":"test","model":"KC868-A8"}' \
  response.json
```
