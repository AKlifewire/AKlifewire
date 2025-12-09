// boards/KC868-A8.h
#pragma once
#include "../core/board_profile.h"

static const int KC868_A8_relayPins[] = {2, 15, 5, 4, 16, 13, 12, 14};
static const int KC868_A8_inputPins[] = {36, 39, 34, 35, 32, 33, 25, 26};
static const int KC868_A8_adcPins[] = {36, 39, 34, 35, 32, 33, 25, 26};

static const BoardProfile KC868_A8 = {
  "KC868-A8",
  8,
  KC868_A8_relayPins,
  8,
  KC868_A8_inputPins,
  8,
  KC868_A8_adcPins,
  true, 16, 17,
  true, {true, 5, 23, 19, 18, -1},
  {NONE, nullptr, 0},
  true, 2
};
