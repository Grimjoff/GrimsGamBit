#pragma once
#include "movegen.h"
#include <iostream>
extern int random_moves;
void uci_loop();
void set_position(Board &board, std::istringstream &ss);
Move random_move(Board &board);