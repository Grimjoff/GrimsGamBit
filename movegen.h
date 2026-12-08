#include <vector>
#include <cstdint>
#include "board.h"
#pragma once


std::vector<Move> move_rc(const Board& board, Bitboard pt);
std::vector<Move> move_dg(const Board& board, Bitboard pt);
std::vector<Move> move_k(const Board& board, Bitboard pt);
std::vector<Move> move_kn(const Board& board, Bitboard pt);
std::vector<Move> move_q(const Board& board, Bitboard pt);
std::vector<Move> move_p(const Board& board, Bitboard pt);
uint64_t get_perft_rec(Board& board, int depth = 2, int curr_depth = 0);
void make_move(Board& board, int from, int to, int pt);