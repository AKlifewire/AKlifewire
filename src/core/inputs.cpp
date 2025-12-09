// core/inputs.cpp
#include "inputs.h"
#include <Arduino.h>

static const BoardProfile* _profile;

void inputs_init(const BoardProfile* p) {
  _profile = p;
  for (int i = 0; i < p->inputCount; i++) {
    pinMode(p->inputPins[i], INPUT_PULLUP);
  }
  Serial.printf("Input driver initialized: %d inputs\n", p->inputCount);
}

bool input_read(uint8_t index) {
  if (index >= _profile->inputCount) return false;
  return digitalRead(_profile->inputPins[index]) == LOW;
}

void inputs_loop() {
}
