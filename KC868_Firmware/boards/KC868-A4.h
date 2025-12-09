// boards/KC868-A4.h
#pragma once
#include "../core/board_profile.h"

static const int KC868_A4_relayPins[] = {2, 15, 5, 4};
static const int KC868_A4_inputPins[] = {36, 39, 27, 14};
static const int KC868_A4_adcPins[] = {36, 39};

static const BoardProfile KC868_A4 = {
  "KC868-A4",
  4,
  KC868_A4_relayPins,
  4,
  KC868_A4_inputPins,
  2,
  KC868_A4_adcPins,
  false,
  false
};
