#include "movegen.h"
#include "attacks.hpp"
#include "board.h"
#include "net.hpp"
#include <cmath>
#include <cstdint>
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
  acc_remove(board, board.whoseTurn, ROOK, rookOld);
  acc_add(board, board.whoseTurn, ROOK, rookNew);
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
    if ((board.pieces[!board.whoseTurn][i] >> captured_sq) & 1)
      acc_remove(board, !board.whoseTurn, i, captured_sq);
    board.pieces[!board.whoseTurn][i] &= ~(1ULL << captured_sq);
  }

  Piece placed = promo != PAWN ? promo : pt;
  acc_remove(board, board.whoseTurn, pt, from);
  acc_add(board, board.whoseTurn, placed, to);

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

bool has_legal_move(Board &board) {
  MoveList list;
  fill_all_moves(board, list);
  Color us = board.whoseTurn;
  for (int i = 0; i < list.count; i++) {
    Board temp_board = board;

    make_move(temp_board, list.moves[i].from, list.moves[i].to,
              list.moves[i].piece);
    int sq = __builtin_ctzll(temp_board.pieces[us][KING]);
    if (!is_square_attacked(temp_board, sq, opposite(us))) {
      return true;
    }
  }
  return false;
}