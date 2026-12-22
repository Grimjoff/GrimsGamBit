#include "attacks.hpp"
#include "board.h"
#include "movegen.h"
#include <cctype>
#include <cstdint>
#include <iostream>
#include <string_view>
#include <vector>

void perft_check(Board &board, int depth) {
  for (int i = 0; i <= depth; i++) {
    uint64_t perft = get_perft_rec(board, i);
    std::cout << "Output for " << i << " moves " << perft << std::endl;
  }
}
int main() {
  get_magic_numbers(false); // rooks
  get_magic_numbers(true);  // bishops
  Board board;
  setup(board, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR"); // default
  // setup(board, "3r4/5k1p/3p2p1/1p1N1p2/5P2/1P1RPKPP/r7/8");
  //  showAllMoves(board);
  //  std::vector<Move> moves = move_kn(board, board.pieces[WHITE][KNIGHT]);
  //  for (const Move& m : moves) {
  //  std::cout << convertbb(m.from) << " -> " << convertbb(m.to) << " (" <<
  //  m.piece << ")\n";
  // int score = eval(board);
  // std::cout << score << std::endl;
  perft_check(board, 5);
};