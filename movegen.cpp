#include "movegen.h"
#include "attacks.hpp"
#include "board.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

void move_rc(const Board &board, Bitboard pt, Color us, MoveList &list) {
  while (pt) {
    int sq = __builtin_ctzll(pt);
    Bitboard curr_moves = get_rook_moves(sq, board.all) & ~board.occupied[us];
    while (curr_moves) {
      int target = __builtin_ctzll(curr_moves);
      list.add({sq, target, ROOK});
      curr_moves &= curr_moves - 1;
    }
    pt &= pt - 1;
  }
};

void move_dg(const Board &board, Bitboard pt, Color us, MoveList &list) {
  while (pt) {
    int sq = __builtin_ctzll(pt);
    Bitboard curr_moves = get_bishop_moves(sq, board.all) & ~board.occupied[us];
    while (curr_moves) {
      int target = __builtin_ctzll(curr_moves);
      list.add({sq, target, BISHOP});
      curr_moves &= curr_moves - 1;
    }
    pt &= pt - 1;
  }
};

void promote(int sq, int target, MoveList &list) {
  list.add({sq, target, PAWN, KNIGHT});
  list.add({sq, target, PAWN, QUEEN});
  list.add({sq, target, PAWN, BISHOP});
  list.add({sq, target, PAWN, ROOK});
}
void move_p(const Board &board, Bitboard pt, Color us, MoveList &list) {
  bool color = us == WHITE;
  int startrow = color ? 6 : 1;
  int sign = color ? -1 : 1;
  while (pt) {
    int sq = __builtin_ctzll(pt);
    int row = (sq - sq % 8) / 8;
    int amt_reps = (row == startrow) ? 2 : 1;

    for (int i = 1; i <= amt_reps; i++) {
      int target = sq + i * sign * 8;
      if ((board.all >> target) & 1) {
        break;
      } else {
        if (target / 8 == 7 || target / 8 == 0) {
          promote(sq, target, list);
        } else {
          list.add({sq, target, PAWN});
        }
      }
    }

    Bitboard curr_moves = PAWN_ATTACKS[color][sq] & board.occupied[!us];
    if (board.ep_sq != 64 && (PAWN_ATTACKS[color][sq] >> board.ep_sq) & 1) {
      curr_moves |= (1ULL << board.ep_sq);
    }

    while (curr_moves) {
      int target = __builtin_ctzll(curr_moves);
      if (target / 8 == 7 || target / 8 == 0) {
        promote(sq, target, list);
      } else {
        list.add({sq, target, PAWN});
      }
      curr_moves &= curr_moves - 1;
    }

    pt &= pt - 1;
  }
};

void move_kn(const Board &board, Bitboard pt, Color us, MoveList &list) {
  while (pt) {
    int sq = __builtin_ctzll(pt);
    Bitboard curr_moves = KNIGHT_ATTACKS[sq] & ~board.occupied[us];
    while (curr_moves) {
      int target = __builtin_ctzll(curr_moves);
      list.add({sq, target, KNIGHT});
      curr_moves &= curr_moves - 1;
    }
    pt &= pt - 1;
  }
}

bool is_square_attacked(const Board &board, int sq, Color by) {
  Bitboard attacked = 0ULL;
  attacked |= KNIGHT_ATTACKS[sq] & board.pieces[by][KNIGHT];
  attacked |= KING_ATTACKS[sq] & board.pieces[by][KING];
  attacked |= PAWN_ATTACKS[!by][sq] & board.pieces[by][PAWN];
  attacked |= get_rook_moves(sq, board.all) &
              (board.pieces[by][ROOK] | board.pieces[by][QUEEN]);
  attacked |= get_bishop_moves(sq, board.all) &
              (board.pieces[by][BISHOP] | board.pieces[by][QUEEN]);

  return attacked != 0;
}

void attempt_castle(const Board &board, MoveList &list) {
  Color color = board.whoseTurn;
  int offset = color == WHITE ? 2 : 0;
  int kingSq = color == WHITE ? 60 : 4;
  int squares[4] = {0, 7, 56, 63};
  for (int i = 0; i < (2); i++) {
    Bitboard needed = (1ULL << kingSq) | (1ULL << squares[i + offset]);
    if ((board.castlers & needed) == needed) {
      bool can_castle = true;
      int direction = squares[i + offset] % 2 == 0 ? -1 : 1;
      for (int j = 0; j < std::abs(squares[i + offset] - kingSq); j++) {
        int sq = kingSq + direction * j;
        if (((j < 3 && is_square_attacked(board, sq, opposite(color))) ||
             (j > 0 && (board.all >> (sq) & 1)))) {
          can_castle = false;
        }
      }
      if (can_castle) {
        list.add({kingSq, kingSq + direction * 2, KING});
      }
    }
  }
}
void move_k(const Board &board, Bitboard pt, Color us, MoveList &list) {
  int sq = __builtin_ctzll(pt);
  Bitboard curr_moves = KING_ATTACKS[sq] & ~board.occupied[us];
  while (curr_moves) {
    int target = __builtin_ctzll(curr_moves);
    list.add({sq, target, KING});
    curr_moves &= curr_moves - 1;
  }
  attempt_castle(board, list);
};

void move_q(const Board &board, Bitboard pt, Color us, MoveList &list) {
  while (pt) {
    int sq = __builtin_ctzll(pt);
    Bitboard current_moves_dg = get_bishop_moves(sq, board.all);
    Bitboard current_moves_rc = get_rook_moves(sq, board.all);
    current_moves_dg |= current_moves_rc;
    current_moves_dg = current_moves_dg & ~board.occupied[us];
    while (current_moves_dg) {
      int target = __builtin_ctzll(current_moves_dg);
      list.add({sq, target, QUEEN});
      current_moves_dg &= current_moves_dg - 1;
    }
    pt &= pt - 1;
  }
}

void castle(Board &board, int rookOld, int rookNew) {
  board.pieces[board.whoseTurn][ROOK] &= ~(1ULL << rookOld);
  board.pieces[board.whoseTurn][ROOK] |= (1ULL << rookNew);
  board.occupied[board.whoseTurn] |= (1ULL << rookNew);
  board.occupied[board.whoseTurn] &= ~(1ULL << rookOld);
}

void make_move(Board &board, int from, int to, Piece pt, Piece promo) {
  board.ep_sq = 64;
  int captured_sq = to;

  if (pt == PAWN) {
    if (from % 8 != to % 8 && !((board.all >> to) & 1)) {
      bool color = board.whoseTurn == WHITE;
      int sign = color ? -1 : 1;
      captured_sq = to - sign * 8;
    }
    if (std::abs(to - from) == 16) {
      board.ep_sq = (from + to) / 2;
    }
  }

  if (pt == KING) {
    if (std::abs(from - to) == 2) {
      int direction = from - to;
      int rookOld = direction > 0 ? to - 2 : to + 1;
      int rookNew = direction > 0 ? rookOld + 3 : rookOld - 2;
      castle(board, rookOld, rookNew);
    }
  }
  board.castlers &= ~((1ULL << from) | (1ULL << to));

  for (int i = 0; i < 6; i++) {
    board.pieces[!board.whoseTurn][i] &= ~(1ULL << captured_sq);
  }

  Piece placed = promo != PAWN ? promo : pt;

  board.pieces[board.whoseTurn][placed] |= (1ULL << to);
  board.pieces[board.whoseTurn][pt] &= ~(1ULL << from);
  board.occupied[board.whoseTurn] &= ~(1ULL << from);
  board.occupied[board.whoseTurn] |= (1ULL << to);
  board.occupied[!board.whoseTurn] &= ~(1ULL << captured_sq);
  board.whoseTurn = board.whoseTurn == WHITE ? BLACK : WHITE;
  board.all = board.occupied[0] | board.occupied[1];
}

bool can_take_king(const Board &board, MoveList &list) {
  Bitboard pt = board.pieces[!board.whoseTurn][KING];
  int sq = __builtin_ctzll(pt);
  for (int i = 0; i < list.count; i++) {
    if (list.moves[i].to == sq) {
      return true;
    }
  }
  return false;
};

void fill_all_moves(Board &board, MoveList &list) {
  move_rc(board, board.pieces[board.whoseTurn][ROOK], board.whoseTurn, list);
  move_dg(board, board.pieces[board.whoseTurn][BISHOP], board.whoseTurn, list);
  move_k(board, board.pieces[board.whoseTurn][KING], board.whoseTurn,
         list); // move to bottom for square attacked checks
  move_kn(board, board.pieces[board.whoseTurn][KNIGHT], board.whoseTurn, list);
  move_p(board, board.pieces[board.whoseTurn][PAWN], board.whoseTurn, list);
  move_q(board, board.pieces[board.whoseTurn][QUEEN], board.whoseTurn, list);
}

uint64_t get_perft_rec(Board &board, int depth, int curr_depth) {
  MoveList list;
  fill_all_moves(board, list);

  if (can_take_king(board, list)) {
    return 0;
  }
  if (curr_depth == depth) {
    return 1;
  }
  uint64_t result = 0;
  for (int i = 0; i < list.count; i++) {
    Board new_board = board;
    make_move(new_board, list.moves[i].from, list.moves[i].to,
              list.moves[i].piece, list.moves[i].promo);
    result += get_perft_rec(new_board, depth, curr_depth + 1);
  }
  return result;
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

bool is_next_row(int a, int b) {
  if (b / 8 == a / 8 - 1) {
    return true;
  } else {
    return false;
  }
}
int eval(Board &board) {
  int points = 0;
  if (board.pieces[opposite(board.whoseTurn)][KING] == 0) {
    points = 9999999;
    if (board.whoseTurn == BLACK) {
      points *= -1;
    }
    return points;
  }

  uint64_t bonus_sq;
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
        bonus_sq = 258704670720;
        while (pt) {
          int sq = __builtin_ctzll(pt);
          points += ((bonus_sq >> sq) & 1) ? 20 : 0;
          points +=
              (is_next_row(sq, sq - 9) && (copy >> (sq - 9) & 1)) ? 10 : 0;
          points += (is_next_row(sq, sq - 7) && copy >> (sq - 7) & 1) ? 10 : 0;
          points += 100;
          pt &= pt - 1;
        }
        break;
      }

      case KING: {
        if (get_total_piece_amount(board) >= 20) {
          int sq = __builtin_ctzll(pt);
          int row = (sq) / 8;
          if (row > 1 && row < 6) {
            points -= 100;
          }
        }
        break;
      }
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
          pt &= pt - 1;
        }
        break;
      }
      case ROOK: {
        while (pt) {
          points += 450;
          pt &= pt - 1;
        }
        break;
      }
      case QUEEN: {
        while (pt) {
          points += 800;
          pt &= pt - 1;
        }
        break;
      }
      default:
        return 0;
      }
    }
  }
  if (board.whoseTurn == BLACK) {
    points *= -1;
  }
  return points;
}

int search(Board &board, int depth, int alpha, int beta) {
  Color us = board.whoseTurn;
  if (is_square_attacked(
          board, __builtin_ctzll(board.pieces[opposite(us)][KING]), us)) {
    return 100000;
  }

  if (depth == 0) {
    return eval(board);
  }

  MoveList list;
  int best = -1000000;
  fill_all_moves(board, list);
  for (int i = 0; i < list.count; i++) {
    Board temp_board = board;
    make_move(temp_board, list.moves[i].from, list.moves[i].to,
              list.moves[i].piece, list.moves[i].promo);
    if (is_square_attacked(temp_board,
                           __builtin_ctzll(temp_board.pieces[us][KING]),
                           opposite(us))) {
      continue;
    }
    int score = -search(temp_board, depth - 1, -beta, -alpha);
    if (score > best) {
      best = score;
    }
    if (best > alpha) {
      alpha = best;
    }
    if (alpha >= beta) {
      break;
    }
  }
  return best;
}

Move find_best_move(Board &board, int depth) {
  Move best_move;
  float best = -INFINITY;
  MoveList list;
  int alpha = -1000000, beta = 1000000;
  fill_all_moves(board, list);
  for (int i = 0; i < list.count; i++) {
    Board temp_board = board;
    make_move(temp_board, list.moves[i].from, list.moves[i].to,
              list.moves[i].piece, list.moves[i].promo);
    int score = -search(temp_board, depth - 1, -beta, -alpha);
    if (score > best) {
      best = score;
      best_move = list.moves[i];
    }
    if (score > alpha) {
      alpha = score;
    }
  }
  return best_move;
}