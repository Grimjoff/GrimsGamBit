#pragma once
#include <cstdint>
#include <string_view>
#include <iostream>

using Bitboard = uint64_t;
enum Color { BLACK, WHITE };
enum Piece { KNIGHT, ROOK, BISHOP, KING, QUEEN, PAWN };
struct Move { int from; int to; char piece; };
struct Board { Bitboard pieces[2][6]{}; Bitboard occupied[2]{}; Bitboard all{}; bool whoseTurn = WHITE; };

void setup(Board& board, std::string_view fen);  
std::string convertbb(int sq);
void print_board(Board& board);
void print_bb(Bitboard board);