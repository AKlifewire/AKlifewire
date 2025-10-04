# Hardware Projects

## SmartHome IoT System

ESP32-based home automation system with comprehensive I/O and communication modules.

## Project Structure

### Main Controller
- **ESP32** - Main microcontroller module
- **POWER** - Power supply management

### Communication Modules
- **USB/CH340** - USB-to-serial interface
- **433MHZ** - RF wireless communication
- **RECEI/TRAN** - Receiver/transmitter circuits
- **RS232port** - Serial communication interface

### Input/Output Modules
- **DIGITALinput** - Digital sensors and switches
- **ANALOGinput** - Analog sensor inputs (ADC)
- **ANALOGoutput** - Analog outputs (DAC)
- **Relays** - Relay control for high-power devices
- **TEMP/HUM** - Temperature and humidity sensors
- **BUZZER** - Audio output module

## Features
- Modular hierarchical design (13 sheets)
- Multiple communication protocols
- Comprehensive sensor integration
- Relay control for home automation
- Professional PCB layout

## Development
- KiCAD 9.0 project
- Version controlled with Git
- Backup system with 26+ versions

## Getting Started
1. Open `smarthome.kicad_pro` in KiCAD
2. Review hierarchical sheets for each module
3. Check PCB layout in `smarthome.kicad_pcb`