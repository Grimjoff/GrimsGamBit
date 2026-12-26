#include "attacks.hpp"
#include "board.h"
#include "movegen.h"
#include <cctype>
#include <cstdint>
#include <iostream>
#include <string_view>

void perft_check(Board &board, int depth) {
  for (int i = 1; i <= depth; i++) {
    uint64_t perft = get_perft_rec(board, i);
    std::cout << "Output for " << i << " moves " << perft << std::endl;
  }
}

void self_play(Board &board) {
  for (int i = 0; i < 100; i++) {
    std::cout << i << ": ";
    Move bestMove = find_best_move(board, 8);
    print_best_move(bestMove);
    make_move(board, bestMove.from, bestMove.to, bestMove.piece,
              bestMove.promo);
  }
}

void play_human(Board &board) {
  for (int i = 0; i < 100; i++) {
    std::cout << i << ": ";
    Move bestMove = find_best_move(board, 6);
    print_best_move(bestMove);
    make_move(board, bestMove.from, bestMove.to, bestMove.piece,
              bestMove.promo);

    std::cout << "Enter Move to continue..." << std::endl;
    std::string input;
    std::getline(std::cin, input);
    Move enemyMove = make_move_wrapper(input);
    make_move(board, enemyMove.from, enemyMove.to, enemyMove.piece,
              enemyMove.promo);
  }
}

int main() {
  get_magic_numbers(false); // rooks
  get_magic_numbers(true);  // bishops
  Board board;
  std::string s = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
  setup(board, s);
  board.whoseTurn = WHITE;

  play_human(board);
};