// core/board_profile.h
#pragma once
#include <cstdint>

struct BoardProfile {
  const char* model;
  uint8_t relayCount;
  const int* relayPins;
  uint8_t inputCount;
  const int* inputPins;
  uint8_t adcCount;
  const int* adcPins;
  bool hasRS485;
  bool hasEthernet;
};
