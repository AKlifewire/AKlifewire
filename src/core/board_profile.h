// core/board_profile.h
#pragma once
#include <cstdint>

enum ExpanderType { NONE, PCF8574, PCF8575, MCP23017 };

struct EthernetConfig {
  bool enabled;
  int csPin;
  int mosi;
  int miso;
  int sclk;
  int resetPin;
};

struct ExpanderConfig {
  ExpanderType type;
  const uint8_t* i2cAddresses;
  uint8_t expanderCount;
};

struct BoardProfile {
  const char* model;
  uint8_t relayCount;
  const int* relayPins;
  uint8_t inputCount;
  const int* inputPins;
  uint8_t adcCount;
  const int* adcPins;
  bool hasRS485;
  int rs485_rx_pin;
  int rs485_tx_pin;
  bool hasEthernet;
  EthernetConfig eth;
  ExpanderConfig expander;
  bool hasBuzzer;
  int buzzerPin;
};
