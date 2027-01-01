#pragma once
#include <cstdint>
#include <iostream>
#include <string_view>

using Bitboard = uint64_t;
const int HIDDEN = 128;
enum Color { BLACK, WHITE };
inline Color opposite(Color c) { return c == WHITE ? BLACK : WHITE; }
enum Piece { KNIGHT, ROOK, BISHOP, KING, QUEEN, PAWN };
struct Move {
  int from;
  int to;
  Piece piece;
  Piece promo = PAWN;
  int score = 0;
};
struct Board {
  Bitboard pieces[2][6]{};
  Bitboard occupied[2]{};
  Bitboard all{};
  Color whoseTurn = WHITE;
  Bitboard castlers =
      0x9100000000000091ULL; // All squares relevant for castling (Start squares
                             // for rooks and kings)
  int ep_sq = 64;
  int16_t acc[2][HIDDEN]{};
};

void setup(Board &board, std::string_view fen);
std::string convertbb(int sq);
void print_board(Board &board);
void print_bb(Bitboard board);
void print_best_move(Move move);
Move make_move_wrapper(Board &board, std::string input);
int convertTObb(std::string input);
std::string unwrap_move(Board &board, Move move);
std::string move_to_uci(Move move);
std::string game_result(Board &board);