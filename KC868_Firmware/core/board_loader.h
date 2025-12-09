// core/board_loader.h
#pragma once
#include "board_profile.h"

const BoardProfile* loadProfileByName(const char* modelName);
const BoardProfile* defaultProfile();
