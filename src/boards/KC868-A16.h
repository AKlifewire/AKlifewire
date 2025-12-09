// boards/KC868-A16.h
#pragma once
#include "../core/board_profile.h"

static const uint8_t KC868_A16_i2c[] = {0x24, 0x25};
static const int KC868_A16_relayPins[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
static const int KC868_A16_inputPins[] = {36, 39, 34, 35, 32, 33, 25, 26, 27, 14, 12, 13, 15, 4, 0, 2};
static const int KC868_A16_adcPins[] = {36, 39, 34, 35, 32, 33};

static const BoardProfile KC868_A16 = {
  "KC868-A16",
  16,
  KC868_A16_relayPins,
  16,
  KC868_A16_inputPins,
  6,
  KC868_A16_adcPins,
  true, 16, 17,
  true, {true, 5, 23, 19, 18, -1},
  {PCF8575, KC868_A16_i2c, 2},
  true, 2
};
