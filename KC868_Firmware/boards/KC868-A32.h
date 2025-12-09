// boards/KC868-A32.h
#pragma once
#include "../core/board_profile.h"

static const int KC868_A32_relayPins[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
                                           16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
static const int KC868_A32_inputPins[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
                                          16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
static const int KC868_A32_adcPins[] = {36, 39, 34, 35};

static const BoardProfile KC868_A32 = {
  "KC868-A32",
  32,
  KC868_A32_relayPins,
  32,
  KC868_A32_inputPins,
  4,
  KC868_A32_adcPins,
  true,
  true
};
