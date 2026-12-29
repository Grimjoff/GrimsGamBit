#include "eval.h"
#include "attacks.hpp"
#include "tables.h"

const int PASSED[] = {0, 10, 20, 35, 60, 100, 150, 0};

bool is_next_row(int a, int b) {
  if (b / 8 == a / 8 - 1) {
    return true;
  } else {
    return false;
  }
}

int get_total_piece_amount(Board &board) {
  int counter = 0;
  Bitboard pt = board.all;
  while (pt) {
    counter++;
    pt &= pt - 1;
  }
  return counter;
}

int get_phase(const Board &board) {
  const int WEIGHT[6] = {1, 2, 1, 0, 4, 0};
  int phase = 0;
  for (int type = 0; type < 6; type++) {
    phase += WEIGHT[type] * __builtin_popcountll(board.pieces[WHITE][type] |
                                                 board.pieces[BLACK][type]);
  }
  return phase > 24 ? 24 : phase;
}

int table_points(const Board &board) {
  int mg = 0, eg = 0;
  for (int color = 0; color < 2; color++) {
    int sign = color == WHITE ? 1 : -1;
    for (int type = 0; type < 6; type++) {
      Bitboard pt = board.pieces[color][type];
      while (pt) {
        int sq = __builtin_ctzll(pt);
        int index = type * 64 + (color == WHITE ? sq : sq ^ 56);
        mg += sign * TABLE[index];
        eg += sign * TABLE[384 + index];
        pt &= pt - 1;
      }
    }
  }
  int phase = get_phase(board);
  return (mg * phase + eg * (24 - phase)) / 24;
}

int eval(Board &board, bool use_tables) {
  int points = 0;
  if (board.pieces[opposite(board.whoseTurn)][KING] == 0) {
    points = 9999999;
    if (board.whoseTurn == BLACK) {
      points *= -1;
    }
    return points;
  }

  Board board_temp = board;
  for (int i = 0; i < 2; i++) {
    if (i == 1) {
      points *= -1;
    }
    for (int j = 0; j < 6; j++) {
      Piece type = Piece(j);
      Bitboard pt = board_temp.pieces[i][j];
      Bitboard copy = pt;
      switch (type) {
      case PAWN: {
        while (pt) {
          int sq = __builtin_ctzll(pt);
          points +=
              (is_next_row(sq, sq - 9) && (copy >> (sq - 9) & 1)) ? 10 : 0;
          points += (is_next_row(sq, sq - 7) && copy >> (sq - 7) & 1) ? 10 : 0;
          points += 100;
          if ((PASSED_MASK[i][sq] & board.pieces[!i][PAWN]) == 0) {
            points += PASSED[i == WHITE ? 6 - sq / 8 : sq / 8 - 1];
          }
          pt &= pt - 1;
        }
        break;
      }

      case KING:
        break;
      case KNIGHT: {
        while (pt) {
          int sq = __builtin_ctzll(pt);
          points += 300;
          points += 5 * KNIGHT_ATTACK_COUNT[sq];
          pt &= pt - 1;
        }
        break;
      }
      case BISHOP: {
        while (pt) {

          points += 320;
          int sq = __builtin_ctzll(pt);
          points += 5 * __builtin_popcountll(get_bishop_moves(sq, board.all) &
                                             ~board.occupied[i]);

          pt &= pt - 1;
        }
        break;
      }
      case ROOK: {
        while (pt) {

          int sq = __builtin_ctzll(pt);
          points += 5 * __builtin_popcountll(get_rook_moves(sq, board.all) &
                                             ~board.occupied[i]);
          points += 450;
          pt &= pt - 1;
        }
        break;
      }
      case QUEEN: {
        while (pt) {
          points += 800;
          int sq = __builtin_ctzll(pt);
          points += 5 * __builtin_popcountll(get_rook_moves(sq, board.all) &
                                             ~board.occupied[i]);
          points += 5 * __builtin_popcountll(get_bishop_moves(sq, board.all) &
                                             ~board.occupied[i]);
          pt &= pt - 1;
        }
        break;
      }
      default:
        return 0;
      }
    }
  }
  if (use_tables) {
    points += table_points(board);
  }
  if (board.whoseTurn == BLACK) {
    points *= -1;
  }
  return points;
}
