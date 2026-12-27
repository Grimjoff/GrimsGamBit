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
      "test_games/v2/Queens_Gambit" + std::to_string(randomInt) + "_v2.txt";
  return filename;
}

void write_to_file(std::string name, std::string move) {
  std::ofstream outFile(name, std::ios::app);
  if (!outFile.is_open()) {
    std::cerr << "Error: Could not open " << name << "\n";
  }
  outFile << move;
  outFile.close();
}

void perft_check(Board &board, int depth) {
  for (int i = 1; i <= depth; i++) {
    uint64_t perft = get_perft_rec(board, i);
    std::cout << "Output for " << i << " moves " << perft << std::endl;
  }
}

void self_play(Board &board, int moves, int depth, std::string fen_setup) {
  std::string name = file_name();
  write_to_file(name, "[SetUp \"1\"]\n[FEN \"" + fen_setup + "\"]\n\n");

  for (int i = 0; i < moves; i++) {
    Move bestMove = find_best_move(board, depth);
    if (bestMove.from < 0) {
      break;
    }
    write_to_file(name, std::to_string(i + 1) + ". ");

    std::string moveDoc = unwrap_move(board, bestMove);

    write_to_file(name, moveDoc);
    make_move(board, bestMove.from, bestMove.to, bestMove.piece,
              bestMove.promo);
    history.push_back(board);

    bestMove = find_best_move(board, depth);
    if (bestMove.from < 0) {
      break;
    }

    moveDoc = unwrap_move(board, bestMove);
    write_to_file(name, moveDoc);
    make_move(board, bestMove.from, bestMove.to, bestMove.piece,
              bestMove.promo);
    history.push_back(board);
  }
  std::string winStr = board.whoseTurn == WHITE ? "0-1" : "1-0";
  write_to_file(name, game_result(board));
}

void play_human(Board &board, int depth) {
  for (int i = 0; i < 100; i++) {
    std::cout << i << ": ";
    Move bestMove = find_best_move(board, depth);
    print_best_move(bestMove);
    make_move(board, bestMove.from, bestMove.to, bestMove.piece,
              bestMove.promo);
    history.push_back(board);

    std::cout << "Enter Move to continue..." << std::endl;
    std::string input;
    std::getline(std::cin, input);
    Move enemyMove = make_move_wrapper(input);
    make_move(board, enemyMove.from, enemyMove.to, enemyMove.piece,
              enemyMove.promo);
    history.push_back(board);
  }
}

int main() {
  get_magic_numbers(false); // rooks
  get_magic_numbers(true);  // bishops
  Board board;
  std::string s =
      "rn1qkbnr/pp2pppp/2p5/5b2/3PN3/8/PPP2PPP/R1BQKBNR w KQkq - 1 5";
  setup(board, s);
  board.whoseTurn = WHITE;
  self_play(board, 100, 6, s);
};