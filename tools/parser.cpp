#include "parser.h"
#include "../src/board.h"
#include "../src/eval.h"
#include "../src/movegen.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

Sample fill_sample(Board &board, double result) {
  Sample s;
  s.board = board;
  s.result = result;
  s.mg = get_phase(board) / 24.0; // plus double mg; in Sample

  int score = eval(board, false);
  s.base = board.whoseTurn == WHITE ? score : -score;

  for (int i = 0; i < 6; i++) {
    Bitboard bb = board.pieces[WHITE][i];
    while (bb) {
      int sq = __builtin_ctzll(bb);
      int pos = i * 64 + sq;
      s.white.push_back(pos);
      bb &= bb - 1;
    }
    Bitboard bb2 = board.pieces[BLACK][i];
    while (bb2) {
      int sq = __builtin_ctzll(bb2);
      int pos = i * 64 + (sq ^ 56);
      s.black.push_back(pos);
      bb2 &= bb2 - 1;
    }
  }
  return s;
}

Record fill_record(Board &board) {
  Record record;
  Color us = board.whoseTurn;

  record.occupied = board.all;
  record.turn = us;

  Bitboard bb = board.all;
  int n = 0;
  while (bb) {
    int sq = __builtin_ctzll(bb);

    for (int c = 0; c < 2; c++) {
      for (int p = 0; p < 6; p++) {
        if ((board.pieces[c][p] >> sq) & 1) {
          int code = p + 8 * c;
          record.pieces[n / 2] |= code << (4 * (n % 2));
        }
      }
    }
    n++;
    bb &= bb - 1;
  }
  return record;
}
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
  std::vector<Board> candidates;
  bool gameOver = false;
  std::string word, rest;
  std::string default_pos = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR";
  Board board;
  double score;
  int moves_in = 0;
  int games = 0;
  bool inCheck = false;
  setup(board, default_pos);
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
        target.push_back(fill_sample(candidates[i], score));
      }
      candidates.clear();
      board = Board();
      setup(board, default_pos);
      moves_in = 0;
      inCheck = false;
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
      candidates.push_back(board);

    make_move(board, move.from, move.to, move.piece, move.promo);
    moves_in++;
    inCheck = contains(word, "+");
  }
  std::cout << "Amount games: " << games << std::endl
            << "Train size: " << train.size() << std::endl
            << "Test size: " << test.size() << std::endl;
}

void python_export(std::string path, std::string out_path) {
  std::ifstream file(path);
  std::ofstream out(out_path, std::ios::binary);
  std::vector<Record> candidates;
  bool added = false;

  bool gameOver = false;
  std::string word, rest;
  std::string default_pos = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR";
  Board board;
  int8_t result;
  int moves_in = 0;
  int games = 0;
  bool inCheck = false;
  setup(board, default_pos);
  if (!file.is_open()) {
    std::cerr << "Something broke while opening the file.";
    return;
  }
  while (file >> word) {
    if (gameOver) {
      games++;
      for (Record &r : candidates) {
        r.result = r.turn == 1 ? result : 2 - result;
        out.write((char *)&r, sizeof(Record));
      }
      candidates.clear();
      board = Board();
      setup(board, default_pos);
      moves_in = 0;
      inCheck = false;
      gameOver = false;
    }
    if (word[0] == '[') {
      if (word != "[Result") {
        std::getline(file, rest);
      } else {
        file >> word;
        if (contains(word, "1-0")) {
          result = 2;
        } else if (contains(word, "0-1")) {
          result = 0;
        } else {
          result = 1;
        }
      }
      continue;
    }
    if (word[0] == '{') {
      if (added) {
        bool has_score = word[1] != '/';
        double score = has_score ? std::stod(word.substr(1)) : 0;
        if (has_score && std::abs(score) < 100) {
          candidates.back().score = std::round(score * 100);
        } else {
          candidates.pop_back();
        }
        added = false;
      }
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
    added = false;
    if (moves_in >= 8 && quiet && !inCheck) {
      candidates.push_back(fill_record(board));
      added = true;
    }

    make_move(board, move.from, move.to, move.piece, move.promo);
    moves_in++;
    inCheck = contains(word, "+");
  }
  std::cout << "Exported a total of " << games << " games." << std::endl;
}
