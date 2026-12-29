#include "parser.h"
#include "../src/board.h"
#include "../src/movegen.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>
bool contains(const std::string &s, const std::string &part) {
  return s.find(part) != std::string::npos;
}

std::array<int, 5> get_piece_advantages(Board &board) {
  std::array<int, 5> diff;
  const Piece TYPES[5] = {PAWN, KNIGHT, BISHOP, ROOK, QUEEN};
  for (int i = 0; i < 5; i++) {
    diff[i] = __builtin_popcountll(board.pieces[WHITE][TYPES[i]]) -
              __builtin_popcountll(board.pieces[BLACK][TYPES[i]]);
  }
  return diff;
}

void load_samples(std::string path, int max_games, std::vector<Sample> &train,
                  std::vector<Sample> &test) {
  std::ifstream file(path);
  std::mt19937 gen(1);
  std::vector<Sample> candidates;
  bool gameOver = false;
  std::string word, rest;
  std::string default_pos = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR";
  Board board;
  double score;
  int moves_in = 0;
  int games = 0;
  bool inCheck;
  setup(board, default_pos);
  std::cout << "test1";
  if (!file.is_open()) {
    std::cerr << "Something broke while opening the file.";
    return;
  }
  while (file >> word) {
    if (gameOver) {
      if (++games >= max_games) {
        break;
      }
      std::shuffle(candidates.begin(), candidates.end(), gen);
      std::vector<Sample> &target = (games % 5 == 0) ? test : train;

      for (int i = 0; i < 10 && i < (int)candidates.size(); i++) {
        target.push_back(candidates[i]);
      }
      candidates.clear();
      board = Board();
      setup(board, default_pos);
      moves_in = 0;
      gameOver = false;
    }
    if (word[0] == '[') {
      if (word != "[Result") {
        std::getline(file, rest);
      } else {
        file >> word;
        if (contains(word, "1-0")) {
          score = 1;
        } else if (contains(word, "0-1")) {
          score = 0;
        } else {
          score = 0.5;
        }
      }
      continue;
    }
    if (word[0] == '{') {
      while (word.back() != '}' && file >> word) {
      }
      continue;
    }
    if (std::isdigit(word[0])) {
      if (word == "1-0" || word == "0-1" || word == "1/2-1/2") {
        gameOver = true;
      }
      continue;
    }

    // only valid moves get this far
    Move move = make_move_wrapper(board, word);
    if (move.from == -1) {
      std::cout << "no match: " << word << " in game " << games << std::endl;
      continue;
    }
    bool quiet = !contains(word, "x") && !contains(word, "=");
    if (moves_in >= 8 && quiet && !inCheck)
      candidates.push_back({board, score, get_piece_advantages(board)});

    make_move(board, move.from, move.to, move.piece, move.promo);
    moves_in++;
    inCheck = contains(word, "+");
  }
  std::cout << "Amount games: " << games << std::endl
            << "Train size: " << train.size() << std::endl
            << "Test size: " << test.size() << std::endl;
}