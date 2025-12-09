// boards/KC868-A8.h
#pragma once
#include "../core/board_profile.h"

static const int KC868_A8_relayPins[] = {4, 5, 15, 2, 16, 17, 18, 19};
static const int KC868_A8_inputPins[] = {34, 35, 32, 33, 39, 36, 25, 26};
static const int KC868_A8_adcPins[] = {34, 35, 32, 33};

static const BoardProfile KC868_A8 = {
  "KC868-A8",
  8,
  KC868_A8_relayPins,
  8,
  KC868_A8_inputPins,
  4,
  KC868_A8_adcPins,
  true,
  true
};
