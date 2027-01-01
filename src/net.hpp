#pragma once
#include "board.h"
#include <algorithm>
#include <fstream>

inline float hidden_weights[768][HIDDEN];
inline float hidden_bias[HIDDEN];
inline float output_weights[HIDDEN];
inline float output_bias;

inline bool load_net(const char *path) {
  std::ifstream file(path, std::ios::binary);
  file.read((char *)hidden_weights, sizeof(hidden_weights));
  file.read((char *)hidden_bias, sizeof(hidden_bias));
  file.read((char *)output_weights, sizeof(output_weights));
  file.read((char *)&output_bias, sizeof(output_bias));
  return bool(file);
}

inline int eval_net(const Board &board) {
  Color us = board.whoseTurn;
  float acc[HIDDEN];
  std::copy(hidden_bias, hidden_bias + HIDDEN, acc);
  float out = output_bias;

  for (int c = 0; c < 2; c++) {
    for (int p = 0; p < 6; p++) {
      Bitboard pt = board.pieces[c][p];
      while (pt) {
        int sq = __builtin_ctzll(pt);
        if (us == BLACK) {
          sq ^= 56;
        }
        int input = 384 * (c != us) + 64 * p + sq;
        for (int i = 0; i < HIDDEN; i++) {
          acc[i] += hidden_weights[input][i];
        }
        pt &= pt - 1;
      }
    }
  }
  for (int i = 0; i < HIDDEN; i++) {
    out += std::clamp(acc[i], 0.0f, 1.0f) * output_weights[i];
  }
  return out * 195;
}

inline void acc_add(Board &board, int color, int piece, int sq) {
  for (int v = 0; v < 2; v++) {
    int s = v == BLACK ? sq ^ 56 : sq;
    int input = 384 * (color != v) + 64 * piece + s;
    for (int i = 0; i < HIDDEN; i++)
      board.acc[v][i] += hidden_weights[input][i];
  }
}

inline void acc_remove(Board &board, int color, int piece, int sq) {
  for (int v = 0; v < 2; v++) {
    int s = v == BLACK ? sq ^ 56 : sq;
    int input = 384 * (color != v) + 64 * piece + s;
    for (int i = 0; i < HIDDEN; i++)
      board.acc[v][i] -= hidden_weights[input][i];
  }
}

inline void acc_fill(Board &board) {
  for (int v = 0; v < 2; v++)
    std::copy(hidden_bias, hidden_bias + HIDDEN, board.acc[v]);

  for (int c = 0; c < 2; c++) {
    for (int p = 0; p < 6; p++) {
      Bitboard pt = board.pieces[c][p];
      while (pt) {
        acc_add(board, c, p, __builtin_ctzll(pt));
        pt &= pt - 1;
      }
    }
  }
}

inline int eval_acc(const Board &board) {
  const float *acc = board.acc[board.whoseTurn];
  float out = output_bias;
  for (int i = 0; i < HIDDEN; i++)
    out += std::clamp(acc[i], 0.0f, 1.0f) * output_weights[i];
  return out * 195;
}