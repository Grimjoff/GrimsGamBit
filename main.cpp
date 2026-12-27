#include "attacks.hpp"
#include "board.h"
#include "movegen.h"
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string_view>

std::string file_name() {
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<> dist(1000, 9999);
  int randomInt = dist(gen);
  std::string filename =
      "test_games/v2/Human_play" + std::to_string(randomInt) + "_v2.txt";
  return filename;
}

void write_to_file(std::string name, std::string move, bool log) {
  if (log) {
    std::ofstream outFile(name, std::ios::app);
    if (!outFile.is_open()) {
      std::cerr << "Error: Could not open " << name << "\n";
    }
    outFile << move;
    outFile.close();
  }
}
void perft_check(Board &board, int depth) {
  for (int i = 1; i <= depth; i++) {
    uint64_t perft = get_perft_rec(board, i);
    std::cout << "Output for " << i << " moves " << perft << std::endl;
  }
}

void self_play(Board &board, int moves, int depth, std::string fen_setup,
               bool log) {
  std::string name = file_name();
  write_to_file(name, "[SetUp \"1\"]\n[FEN \"" + fen_setup + "\"]\n\n", log);

  for (int i = 0; i < moves; i++) {
    Move bestMove = find_best_move(board, depth);
    if (bestMove.from < 0) {
      break;
    }
    write_to_file(name, std::to_string(i + 1) + ". ", log);

    std::string moveDoc = unwrap_move(board, bestMove);

    write_to_file(name, moveDoc, log);
    make_move(board, bestMove.from, bestMove.to, bestMove.piece,
              bestMove.promo);
    history.push_back(board);

    bestMove = find_best_move(board, depth);
    if (bestMove.from < 0) {
      break;
    }

    moveDoc = unwrap_move(board, bestMove);
    write_to_file(name, moveDoc, log);
    make_move(board, bestMove.from, bestMove.to, bestMove.piece,
              bestMove.promo);
    history.push_back(board);
  }
  std::string winStr = board.whoseTurn == WHITE ? "0-1" : "1-0";
  write_to_file(name, game_result(board), log);
}

void play_human(Board &board, int depth, std::string fen_setup, bool log) {
  std::string name = file_name();
  write_to_file(name, "[SetUp \"1\"]\n[FEN \"" + fen_setup + "\"]\n\n", log);

  for (int i = 0; i < 100; i++) {
    Move bestMove = find_best_move(board, depth);
    if (bestMove.from < 0) {
      break;
    }
    std::cout << i + 1 << ": ";
    print_best_move(bestMove);

    write_to_file(name, std::to_string(i + 1) + ". ", log);
    write_to_file(name, unwrap_move(board, bestMove), log);
    make_move(board, bestMove.from, bestMove.to, bestMove.piece,
              bestMove.promo);
    history.push_back(board);

    if (!has_legal_move(board)) {
      break;
    }

    std::cout << "Enter Move to continue..." << std::endl;
    std::string input;
    std::getline(std::cin, input);
    Move enemyMove = make_move_wrapper(input);

    write_to_file(name, unwrap_move(board, enemyMove), log);
    make_move(board, enemyMove.from, enemyMove.to, enemyMove.piece,
              enemyMove.promo);
    history.push_back(board);
  }
  std::string result = game_result(board);
  write_to_file(name, result, log);
  std::cout << "Game over: " << result << std::endl;
}

int main() {
  get_magic_numbers(false); // rooks
  get_magic_numbers(true);  // bishops
  Board board;
  std::string s =
      "rnbqkb1r/1p2pppp/p2p1n2/8/3NP3/2N5/PPP2PPP/R1BQKB1R w KQkq - 0 6";
  setup(board, s);
  board.whoseTurn = BLACK;
  board.castlers = 0;
  play_human(board, 30, s, false);
};