// core/relay.cpp
#include "relay.h"
#include <Arduino.h>

static const BoardProfile* _profile;
static uint8_t* relayStates;

void relay_init(const BoardProfile* p) {
  _profile = p;
  relayStates = (uint8_t*)calloc(p->relayCount, sizeof(uint8_t));
  
  for (int i = 0; i < p->relayCount; i++) {
    pinMode(p->relayPins[i], OUTPUT);
    digitalWrite(p->relayPins[i], HIGH);
    relayStates[i] = 0;
  }
  Serial.printf("Relay driver initialized: %d relays\n", p->relayCount);
}

void relay_set(uint8_t index, bool on) {
  if (index >= _profile->relayCount) return;
  digitalWrite(_profile->relayPins[index], on ? LOW : HIGH);
  relayStates[index] = on;
}

bool relay_get(uint8_t index) {
  if (index >= _profile->relayCount) return false;
  return relayStates[index];
}

void relay_toggle(uint8_t index) {
  relay_set(index, !relay_get(index));
}
