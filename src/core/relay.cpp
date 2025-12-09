// core/relay.cpp
#include "relay.h"
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>

static const BoardProfile* _profile;
static uint8_t* relayStates;
static bool useExpander = false;
static Preferences prefs;

void relay_init(const BoardProfile* p) {
  _profile = p;
  if (relayStates) free(relayStates);
  relayStates = (uint8_t*)calloc(p->relayCount, sizeof(uint8_t));
  if (!prefs.begin("relay", false)) {
    Serial.println("Failed to open relay preferences");
    return;
  }
  
  if (p->expander.type != NONE && p->expander.expanderCount > 0) {
    useExpander = true;
    Serial.printf("Relay driver: I/O expander support not yet implemented\n");
  } else {
    useExpander = false;
    for (int i = 0; i < p->relayCount; i++) {
      pinMode(p->relayPins[i], OUTPUT);
      digitalWrite(p->relayPins[i], HIGH);
    }
    Serial.printf("Relay driver: %d GPIO relays\n", p->relayCount);
  }
  relay_restore_states();
}

void relay_set(uint8_t index, bool on) {
  if (index >= _profile->relayCount) return;
  
  if (useExpander) {
    Serial.println("Expander relay control not implemented");
  } else {
    digitalWrite(_profile->relayPins[index], on ? LOW : HIGH);
  }
  relayStates[index] = on;
  relay_save_state(index, on);
}

bool relay_get(uint8_t index) {
  if (index >= _profile->relayCount) return false;
  return relayStates[index];
}

void relay_toggle(uint8_t index) {
  relay_set(index, !relay_get(index));
}

void relay_save_state(uint8_t index, bool on) {
  if (!prefs.begin("relay", false)) return;
  char key[8];
  sprintf(key, "r%d", index);
  prefs.putBool(key, on);
  prefs.end();
}

void relay_restore_states() {
  if (!prefs.begin("relay", true)) {
    Serial.println("Failed to restore relay states");
    return;
  }
  for (int i = 0; i < _profile->relayCount; i++) {
    char key[8];
    sprintf(key, "r%d", i);
    bool state = prefs.getBool(key, false);
    if (useExpander) {
      // Expander restore not implemented
    } else {
      digitalWrite(_profile->relayPins[i], state ? LOW : HIGH);
    }
    relayStates[i] = state;
  }
  prefs.end();
  Serial.println("Relay states restored from NVS");
}
