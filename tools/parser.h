#pragma once
#include "../src/board.h"

struct Sample {
  Board board;
  double result;
  std::vector<int> white;
  std::vector<int> black;
  double base;
  double mg;
};
std::array<int, 5> get_piece_advantages(Board &board);
void load_samples(std::string path, int max_games, std::vector<Sample> &train,
                  std::vector<Sample> &test);