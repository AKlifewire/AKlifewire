// core/mqtt.h
#pragma once
#include "board_profile.h"

void mqtt_init(const BoardProfile* p);
void mqtt_loop();
void mqtt_publish_manifest();
