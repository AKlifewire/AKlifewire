// core/buzzer.h
#pragma once
#include "board_profile.h"

void buzzer_init(const BoardProfile* p);
void buzzer_beep(int duration = 100);
void buzzer_on();
void buzzer_off();
void buzzer_pattern_emergency();
void buzzer_pattern_warning();
void buzzer_tone(int frequency, int duration);
