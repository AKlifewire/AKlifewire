// core/buzzer.cpp
#include "buzzer.h"
#include <Arduino.h>

static const BoardProfile* _profile;
static bool _initialized = false;

void buzzer_init(const BoardProfile* p) {
  _profile = p;
  if (p->hasBuzzer) {
    pinMode(p->buzzerPin, OUTPUT);
    digitalWrite(p->buzzerPin, LOW);
    _initialized = true;
    Serial.printf("Buzzer initialized on pin %d\n", p->buzzerPin);
  }
}

void buzzer_beep(int duration) {
  if (!_initialized || !_profile->hasBuzzer) return;
  digitalWrite(_profile->buzzerPin, HIGH);
  delay(duration);
  digitalWrite(_profile->buzzerPin, LOW);
}

void buzzer_on() {
  if (!_initialized || !_profile->hasBuzzer) return;
  digitalWrite(_profile->buzzerPin, HIGH);
}

void buzzer_off() {
  if (!_initialized || !_profile->hasBuzzer) return;
  digitalWrite(_profile->buzzerPin, LOW);
}

void buzzer_pattern_emergency() {
  if (!_initialized || !_profile->hasBuzzer) return;
  for (int i = 0; i < 5; i++) {
    digitalWrite(_profile->buzzerPin, HIGH);
    delay(200);
    digitalWrite(_profile->buzzerPin, LOW);
    delay(200);
  }
}

void buzzer_pattern_warning() {
  if (!_initialized || !_profile->hasBuzzer) return;
  for (int i = 0; i < 3; i++) {
    digitalWrite(_profile->buzzerPin, HIGH);
    delay(100);
    digitalWrite(_profile->buzzerPin, LOW);
    delay(400);
  }
}

void buzzer_tone(int frequency, int duration) {
  if (!_initialized || !_profile->hasBuzzer) return;
  ledcAttachPin(_profile->buzzerPin, 0);
  ledcWriteTone(0, frequency);
  delay(duration);
  ledcWriteTone(0, 0);
  ledcDetachPin(_profile->buzzerPin);
  pinMode(_profile->buzzerPin, OUTPUT);
}
