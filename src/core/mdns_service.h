// core/mdns_service.h
#pragma once
#include "board_profile.h"

void mdns_init(const BoardProfile* p);
void mdns_update();
