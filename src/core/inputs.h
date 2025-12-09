// core/inputs.h
#pragma once
#include "board_profile.h"

void inputs_init(const BoardProfile* p);
bool input_read(uint8_t index);
void inputs_loop();
