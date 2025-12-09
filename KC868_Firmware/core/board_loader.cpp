// core/board_loader.cpp
#include "board_loader.h"
#include "../boards/KC868-A4.h"
#include "../boards/KC868-A6.h"
#include "../boards/KC868-A8.h"
#include "../boards/KC868-A16.h"
#include "../boards/KC868-A32.h"
#include <string.h>

const BoardProfile* loadProfileByName(const char* modelName) {
  if (!modelName) return &KC868_A4;
  if (strcmp(modelName, "KC868-A4") == 0) return &KC868_A4;
  if (strcmp(modelName, "KC868-A6") == 0) return &KC868_A6;
  if (strcmp(modelName, "KC868-A8") == 0) return &KC868_A8;
  if (strcmp(modelName, "KC868-A16") == 0) return &KC868_A16;
  if (strcmp(modelName, "KC868-A32") == 0) return &KC868_A32;
  return &KC868_A4;
}

const BoardProfile* defaultProfile() {
  return &KC868_A4;
}
