#pragma once
#include "board.h"
#include <algorithm>
#include <cmath>
#include <fstream>

#ifndef NET_FILE
#define NET_FILE "../nets/gen4.bin"
#endif

inline const unsigned char net_data[] = {
#embed NET_FILE
};

inline float hidden_weights[768][HIDDEN];
inline float hidden_bias[HIDDEN];
inline float output_weights[HIDDEN];
inline float output_bias;

inline int16_t hidden_weights_q[768][HIDDEN];
inline int16_t hidden_bias_q[HIDDEN];
inline int16_t output_weights_q[HIDDEN];

inline bool load_net() {
  const unsigned char *p = net_data;
  auto take = [&](void *target, size_t size) {
    std::memcpy(target, p, size);
    p += size;
  };
  take(hidden_weights, sizeof(hidden_weights));
  take(hidden_bias, sizeof(hidden_bias));
  take(output_weights, sizeof(output_weights));
  take(&output_bias, sizeof(output_bias));

  for (int k = 0; k < 768; k++)
    for (int i = 0; i < HIDDEN; i++)
      hidden_weights_q[k][i] = std::round(hidden_weights[k][i] * 255);
  for (int i = 0; i < HIDDEN; i++) {
    hidden_bias_q[i] = std::round(hidden_bias[i] * 255);
    output_weights_q[i] = std::round(output_weights[i] * 4096);
  }
  return true;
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
      board.acc[v][i] += hidden_weights_q[input][i];
  }
}

inline void acc_remove(Board &board, int color, int piece, int sq) {
  for (int v = 0; v < 2; v++) {
    int s = v == BLACK ? sq ^ 56 : sq;
    int input = 384 * (color != v) + 64 * piece + s;
    for (int i = 0; i < HIDDEN; i++)
      board.acc[v][i] -= hidden_weights_q[input][i];
  }
}

inline void acc_fill(Board &board) {
  for (int v = 0; v < 2; v++)
    std::copy(hidden_bias_q, hidden_bias_q + HIDDEN, board.acc[v]);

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
  const int16_t *acc = board.acc[board.whoseTurn];
  int sum = 0;
  for (int i = 0; i < HIDDEN; i++)
    sum += std::clamp<int16_t>(acc[i], 0, 255) * output_weights_q[i];
  return (sum / (255.0f * 4096) + output_bias) * 195;
}