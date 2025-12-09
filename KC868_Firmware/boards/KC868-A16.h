// boards/KC868-A16.h
#pragma once
#include "../core/board_profile.h"

static const int KC868_A16_relayPins[] = {2, 15, 5, 4, 16, 13, 12, 14, 27, 26, 25, 33, 32, 21, 22, 23};
static const int KC868_A16_inputPins[] = {36, 39, 34, 35, 32, 33, 25, 26, 27, 14, 12, 13, 15, 2, 0, 4};
static const int KC868_A16_adcPins[] = {36, 39, 34, 35};

static const BoardProfile KC868_A16 = {
  "KC868-A16",
  16,
  KC868_A16_relayPins,
  16,
  KC868_A16_inputPins,
  4,
  KC868_A16_adcPins,
  true,
  true
};
