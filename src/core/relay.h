// core/relay.h
#pragma once
#include "board_profile.h"

void relay_init(const BoardProfile* p);
void relay_set(uint8_t index, bool on);
bool relay_get(uint8_t index);
void relay_toggle(uint8_t index);
void relay_save_state(uint8_t index, bool on);
void relay_restore_states();
