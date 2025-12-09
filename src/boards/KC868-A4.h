// boards/KC868-A4.h
#pragma once
#include "../core/board_profile.h"

static const int KC868_A4_relayPins[] = {2, 15, 5, 4};
static const int KC868_A4_inputPins[] = {36, 39, 34, 35};
static const int KC868_A4_adcPins[] = {36, 39, 34, 35};

static const BoardProfile KC868_A4 = {
  "KC868-A4",
  4,
  KC868_A4_relayPins,
  4,
  KC868_A4_inputPins,
  4,
  KC868_A4_adcPins,
  true, 16, 17,
  true, {true, 5, 23, 19, 18, -1},
  {NONE, nullptr, 0},
  true, 2
};
