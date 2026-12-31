#pragma once
#include "board.h"
#include "eval.h"
#include "movegen.h"
#include <chrono>
#include <cstdint>

extern std::vector<Board> history;
extern double time_limit;

Move find_best_move(Board &board, int max_depth);
bool has_legal_move(Board &board);