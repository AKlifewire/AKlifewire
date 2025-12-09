# KC868 Universal Firmware Architecture

Production-ready firmware for KinCore/Kincony KC868 smart home devices (A4, A6, A8, A16, A32).

## Features

- **Universal Binary**: Single firmware supports all board models via runtime detection
- **Board Profiles**: Hardware abstraction through configuration files
- **Captive Portal**: First-boot setup for model selection and WiFi configuration
- **Local Web UI**: Dynamic control interface based on board capabilities
- **MQTT Integration**: Auto-publishes device manifest for cloud registration
- **OTA Updates**: Over-the-air firmware updates via ArduinoOTA and HTTP
- **NVS Storage**: Persistent configuration in ESP32 flash

## Quick Start

### 1. Build Universal Firmware

```bash
cd KC868_Firmware
pio run -e universal
```

### 2. Flash to Device

```bash
pio run -e universal -t upload
```

### 3. First Boot Setup

1. Device creates WiFi AP: `KinCore-Setup`
2. Connect to AP and navigate to any URL (captive portal)
3. Select your board model (A4/A6/A8/A16/A32)
4. Enter WiFi credentials
5. Device reboots and connects to your network

### 4. Access Web UI

Find device IP (check router or serial monitor) and open in browser:
```
http://<device-ip>/
```

## Build Modes

### Universal Build (Recommended)
Single binary for all boards, model selected at runtime:
```bash
pio run -e universal
```

### Board-Specific Builds
Optimized builds for specific models:
```bash
pio run -e KC868-A8
pio run -e KC868-A16
```

## Architecture

```
boards/          - Board profile definitions (pin mappings, capabilities)
core/            - Hardware abstraction layer (relay, input, MQTT, OTA, web UI)
src/             - Main firmware entry point
tools/           - Manufacturing and configuration utilities
```

## Adding New Boards

1. Create `boards/KC868-NEW.h` with pin definitions
2. Add profile to `core/board_loader.cpp`
3. Add build environment to `platformio.ini`
4. Update captive portal dropdown in `core/webui.cpp`

## MQTT Manifest Format

Device publishes to `devices/{deviceId}/manifest`:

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

## Manufacturing Tool

Set model via HTTP (for production line):

```bash
python tools/set_model.py 192.168.4.1 KC868-A8
```

## OTA Updates

### Local Network OTA
Device hostname: `KC868-<model>`
Use Arduino IDE or PlatformIO OTA upload

### HTTP OTA
```cpp
ota_check_and_update("https://your-server.com/firmware.bin");
```

## Pin Mappings

See individual board files in `boards/` directory:
- `KC868-A4.h` - 4 relays, 4 inputs
- `KC868-A6.h` - 6 relays, 6 inputs
- `KC868-A8.h` - 8 relays, 8 inputs
- `KC868-A16.h` - 16 relays, 16 inputs
- `KC868-A32.h` - 32 relays, 32 inputs (I/O expanders)

## Security Notes

**Production Checklist:**
- [ ] Add authentication to web UI
- [ ] Implement OTA signature verification
- [ ] Use device-specific AWS IoT certificates
- [ ] Enable HTTPS for web UI
- [ ] Add rate limiting to API endpoints
- [ ] Implement secure boot
- [ ] Add hardware watchdog

## Dependencies

- PlatformIO or Arduino IDE
- ESP32 Arduino Core
- PubSubClient (MQTT)
- ArduinoJson

## License

MIT License - See LICENSE file
