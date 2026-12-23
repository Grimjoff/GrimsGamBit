#include "board.h"
#include <cstdint>
#include <vector>
#pragma once

struct MoveList {
  Move moves[256];
  int count = 0;

  inline void add(Move m) { moves[count++] = m; }
};
void move_rc(const Board &board, Bitboard pt, Color us, MoveList &list);
void move_dg(const Board &board, Bitboard pt, Color us, MoveList &list);
void move_k(const Board &board, Bitboard pt, Color us, MoveList &list);
void move_kn(const Board &board, Bitboard pt, Color us, MoveList &list);
void move_q(const Board &board, Bitboard pt, Color us, MoveList &list);
void move_p(const Board &board, Bitboard pt, Color us, MoveList &list);
uint64_t get_perft_rec(Board &board, int depth = 2, int curr_depth = 0);
void make_move(Board &board, int from, int to, Piece pt, Piece promo = PAWN);
std::vector<Move> find_best_move(Board board, int top = 1, int depth = 3,
                                 int curr_depth = 0);
int eval(Board &board);
bool same_row_square(int a, int b);
int get_total_piece_amount(Board &board);
