// boards/KC868-A6.h
#pragma once
#include "../core/board_profile.h"

static const int KC868_A6_relayPins[] = {2, 15, 5, 4, 16, 13};
static const int KC868_A6_inputPins[] = {36, 39, 34, 35, 32, 33};
static const int KC868_A6_adcPins[] = {36, 39, 34, 35, 32, 33};

static const BoardProfile KC868_A6 = {
  "KC868-A6",
  6,
  KC868_A6_relayPins,
  6,
  KC868_A6_inputPins,
  6,
  KC868_A6_adcPins,
  true, 16, 17,
  true, {true, 5, 23, 19, 18, -1},
  {NONE, nullptr, 0},
  true, 2
};
