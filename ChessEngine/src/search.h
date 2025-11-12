#pragma once

#include "Position.h"

int search(Position& __post, int depth);
int search_ab(Position& pos, int depth, int alpha, int beta);
