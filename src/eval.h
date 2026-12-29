#pragma once
#include "board.h"
int get_phase(const Board &board);
int eval(Board &board, bool use_tables = true);
