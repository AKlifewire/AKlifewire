// core/ota.h
#pragma once
#include "board_profile.h"

void ota_init(const BoardProfile* p);
void ota_loop();
void ota_check_and_update(const char* url);
