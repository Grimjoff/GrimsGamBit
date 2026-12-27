#pragma once
#include "movegen.h"
#include <iostream>

void uci_loop();
void set_position(Board &board, std::istringstream &ss);
