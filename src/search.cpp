#include "search.h"
#include "attacks.hpp"
#include "board.h"
#include "movegen.h"
#include "net.hpp"
#include <cmath>
const int TT_SIZE = 1 << 20;
std::vector<TTEntry> table(TT_SIZE);

const int VALUE[] = {300, 450, 320, 0, 800, 100};
std::vector<Board> history;
Move Killers[32][2];
int quiet_history[2][64][64];
bool better(const Move &a, const Move &b) { return a.score > b.score; }

bool seen_before(const Board &board) {
  bool seen = false;
  for (const Board &boardH : history) {
    if (seen) {
      return true;
    }
    if (boardH.whoseTurn != board.whoseTurn) {
      continue;
    }
    if (boardH.castlers != board.castlers || boardH.ep_sq != board.ep_sq)
      continue;

    if (boardH.all != board.all) {
      continue;
    }
    bool same = true;
    for (int c = 0; c < 2; c++) {
      for (int i = 0; i < 6; i++) {
        if (boardH.pieces[c][i] != board.pieces[c][i]) {
          same = false;
        }
      }
    }
    if (same) {
      return true;
    };
  }
  return false;
}

void order_moves(Board &board, MoveList &list, int moveCount) {
  Color them = opposite(board.whoseTurn);
  for (int i = 0; i < list.count; i++) {
    Move &move = list.moves[i];
    for (int p = 0; p < 6; p++) {
      if ((board.pieces[them][p] >> move.to) & 1) {
        if (VALUE[move.piece] > VALUE[p] + 50 &&
            is_square_attacked(board, move.to, them)) {
          move.score = 750000 + 10 * VALUE[p] - VALUE[move.piece];
        } else {
          move.score = 1000000 + 10 * VALUE[p] - VALUE[move.piece];
        }
      }
    }
    if (move.score == 0) {
      const Move &k1 = Killers[moveCount][0];
      const Move &k2 = Killers[moveCount][1];
      if (move.from == k1.from && move.to == k1.to) {
        move.score = 900000;
      } else if (move.from == k2.from && move.to == k2.to) {
        move.score = 800000;
      } else {
        move.score =
            std::min(quiet_history[opposite(them)][move.from][move.to], 700000);
      }
    }
  }
  std::sort(list.moves, list.moves + list.count, better);
}

std::chrono::steady_clock::time_point search_start;
bool stop_search = false;
uint64_t nodes = 0;
double time_limit = 3;

bool time_up() {
  nodes++;
  if (nodes % 2048 == 0) {
    std::chrono::duration<double> passed =
        std::chrono::steady_clock::now() - search_start;
    if (passed.count() > time_limit)
      stop_search = true;
  }
  return stop_search;
}

int quiesce(Board &board, int alpha, int beta) {
  if (time_up())
    return 0;

  Color us = board.whoseTurn;

  if (is_square_attacked(
          board, __builtin_ctzll(board.pieces[opposite(us)][KING]), us)) {
    return 100000;
  }
  int best = eval_acc(board);
  if (best >= beta) {
    return best;
  }
  if (best >= alpha) {
    alpha = best;
  }
  MoveList list;
  fill_all_moves(board, list);
  order_moves(board, list, 0);

  for (int i = 0; i < list.count; i++) {
    if (list.moves[i].score <= 1000000) {
      continue;
    }
    Board temp_board = board;
    make_move(temp_board, list.moves[i].from, list.moves[i].to,
              list.moves[i].piece, list.moves[i].promo);
    if (is_square_attacked(temp_board,
                           __builtin_ctzll(temp_board.pieces[us][KING]),
                           opposite(us))) {
      continue;
    }
    int score = -quiesce(temp_board, -beta, -alpha);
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

int search(Board &board, int depth, int alpha, int beta, int moveCount,
           bool can_null = true) {
  if (time_up())
    return 0;
  Color us = board.whoseTurn;
  if (depth >= 4 && seen_before(board))
    return 0;

  if (is_square_attacked(
          board, __builtin_ctzll(board.pieces[opposite(us)][KING]), us)) {
    return 100000;
  }

  if (depth == 0) {
    return (quiesce(board, alpha, beta));
  }
  uint64_t hash = get_hash(board);
  TTEntry &entry = table[hash & (TT_SIZE - 1)];
  int old_alpha = alpha;
  if (entry.hash == hash && entry.depth >= depth &&
      std::abs(entry.score) < 90000) {
    if (entry.type == EXACT)
      return entry.score;
    if (entry.type == AT_LEAST && entry.score >= beta) {
      return entry.score;
    }
    if (entry.type == AT_MOST && entry.score <= alpha) {
      return entry.score;
    }
  }

  bool in_check = is_square_attacked(
      board, __builtin_ctzll(board.pieces[us][KING]), opposite(us));

  bool has_piece = board.pieces[us][KNIGHT] | board.pieces[us][BISHOP] |
                   board.pieces[us][ROOK] | board.pieces[us][QUEEN];

  if (!in_check && depth <= 6 && std::abs(beta) < 90000) {
    int static_eval = eval_acc(board);
    if (static_eval - 100 * depth >= beta)
      return static_eval;
  }
  int score;
  if (can_null && !in_check && has_piece && depth >= 3 && beta < 90000) {
    Board temp_board = board;
    temp_board.whoseTurn = opposite(us);
    temp_board.ep_sq = 64;
    int score =
        -search(temp_board, depth - 3, -beta, -beta + 1, moveCount + 1, false);
    if (score >= beta) {
      return score;
    }
  }
  MoveList list;
  Move best_move = {-1, -1, PAWN};

  int best = -1000000;
  fill_all_moves(board, list);
  order_moves(board, list, moveCount);

  if (entry.hash == hash) {
    for (int i = 0; i < list.count; i++) {
      const Move &m = list.moves[i];
      if (m.from == entry.best_move.from && m.to == entry.best_move.to &&
          m.promo == entry.best_move.promo) {
        std::rotate(list.moves, list.moves + i, list.moves + i + 1);
        break;
      }
    }
  }
  int legal_moves = 0;
  for (int i = 0; i < list.count; i++) {
    Board temp_board = board;
    Move &m = list.moves[i];
    make_move(temp_board, m.from, m.to, m.piece, m.promo);
    if (is_square_attacked(temp_board,
                           __builtin_ctzll(temp_board.pieces[us][KING]),
                           opposite(us))) {
      continue;
    }
    legal_moves++;
    if (depth >= 3 && legal_moves > 4 && m.score < 800000 && !in_check) {
      int r = 1 + std::log(depth) * std::log(legal_moves) / 2.25;
      score = -search(temp_board, std::max(1, depth - 1 - r), -alpha - 1,
                      -alpha, moveCount + 1);
      if (score > alpha) {
        score = -search(temp_board, depth - 1, -beta, -alpha, moveCount + 1);
      }

    } else {
      score = -search(temp_board, depth - 1, -beta, -alpha, moveCount + 1);
    }

    if (score > best) {
      best = score;
    }
    if (best > alpha) {
      alpha = best;
      best_move = m;
    }
    if (alpha >= beta) {
      if (m.score <= 1000000) {
        if (Killers[moveCount][0].to != m.to ||
            Killers[moveCount][0].from != m.from) {
          Killers[moveCount][1] = Killers[moveCount][0];
          Killers[moveCount][0] = m;
        }
        quiet_history[us][m.from][m.to] += 1;
      }

      break;
    }
  }
  if (best == -1000000) {
    return in_check ? -(900000 + depth) : 0;
  }
  if (!stop_search) {
    if (best_move.from == -1 && entry.hash == hash)
      best_move = entry.best_move;

    entry.hash = hash;
    entry.best_move = best_move;
    entry.score = best;
    entry.depth = depth;
    if (best <= old_alpha)
      entry.type = AT_MOST;
    else if (best >= beta)
      entry.type = AT_LEAST;
    else
      entry.type = EXACT;
  }
  return best;
}

Move find_best_move(Board &board, int max_depth) {
  search_start = std::chrono::steady_clock::now();
  stop_search = false;
  nodes = 0;
  std::memset(quiet_history, 0, sizeof(quiet_history));
  Color us = board.whoseTurn;
  Move best_move = {-1, -1, PAWN};
  MoveList list;
  fill_all_moves(board, list);
  order_moves(board, list, 0);
  for (int depth = 1; depth <= max_depth; depth++) {
    int alpha = -1000000, beta = 1000000;
    float best = -INFINITY;
    Move depth_best = best_move;

    // Move best move to front of list -> start with best move in depth 5 when
    // looking at depth 6 to save time
    for (int i = 1; i < list.count; i++) {
      if (list.moves[i].from == best_move.from &&
          list.moves[i].to == best_move.to &&
          list.moves[i].promo == best_move.promo) {
        std::swap(list.moves[0], list.moves[i]);
      }
    }

    for (int i = 0; i < list.count; i++) {
      Board temp_board = board;
      make_move(temp_board, list.moves[i].from, list.moves[i].to,
                list.moves[i].piece, list.moves[i].promo);
      if (is_square_attacked(temp_board,
                             __builtin_ctzll(temp_board.pieces[us][KING]),
                             opposite(us))) {
        continue;
      }
      int score = -search(temp_board, depth - 1, -beta, -alpha, 1);
      if (score > best) {
        best = score;
        depth_best = list.moves[i];
      }
      if (score > alpha) {
        alpha = score;
      }
    }

    if (stop_search) {
      if (best_move.from == -1) {
        best_move = depth_best;
      }
      break;
    }
    best_move = depth_best;
    if (best_move.from >= 0) {
      std::chrono::duration<double, std::milli> passed =
          std::chrono::steady_clock::now() - search_start;
      std::cout << "info depth " << depth << " score cp " << (int)best
                << " nodes " << nodes << " time " << (int)passed.count()
                << std::endl;
    }
  }
  return best_move;
}
