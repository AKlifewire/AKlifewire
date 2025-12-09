// boards/KC868-A32.h
#pragma once
#include "../core/board_profile.h"

static const uint8_t KC868_A32_i2c[] = {0x24, 0x25, 0x26, 0x27};
static const int KC868_A32_relayPins[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
                                           16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
static const int KC868_A32_inputPins[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
static const int KC868_A32_adcPins[] = {36, 39, 34, 35, 32, 33};

static const BoardProfile KC868_A32 = {
  "KC868-A32",
  32,
  KC868_A32_relayPins,
  16,
  KC868_A32_inputPins,
  6,
  KC868_A32_adcPins,
  true, 16, 17,
  true, {true, 5, 23, 19, 18, -1},
  {PCF8574, KC868_A32_i2c, 4},
  true, 2
};
