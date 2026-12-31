#pragma once
#include "../src/board.h"
#include <cstdint>
#include <sys/types.h>

struct Sample {
  Board board;
  double result;
  std::vector<int> white;
  std::vector<int> black;
  double base;
  double mg;
};

struct Record {
  uint64_t occupied;
  uint8_t pieces[16]{};
  int16_t score;
  uint8_t result;
  uint8_t turn;
  uint8_t unused[4]{};
};

std::array<int, 5> get_piece_advantages(Board &board);
void load_samples(std::string path, int max_games, std::vector<Sample> &train,
                  std::vector<Sample> &test);
void python_export(std::string path, std::string out_path);
