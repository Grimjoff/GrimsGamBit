#pragma once
#include "board.h"
#include <array>
#include <cstdint>
#include <random>

enum TTType { EXACT, AT_LEAST, AT_MOST };

struct TTEntry {
  uint64_t hash = 0;
  Move best_move;
  int score = 0;
  int depth = -1;
  TTType type;
};

// Single Line consts
inline std::array<Bitboard, 64> ROOK_MAGICS{};
inline std::array<std::array<uint64_t, 4096>, 64> ROOK_ATTACKS{};

inline std::array<Bitboard, 64> BISHOP_MAGICS{};
inline std::array<std::array<uint64_t, 4096>, 64> BISHOP_ATTACKS{};

inline std::mt19937_64 gen(1);
inline uint64_t piece_hashes[2][6][64];
inline uint64_t castle_hashes[64];
inline uint64_t ep_hashes[65];
inline uint64_t black_hash;
// Other Const expressions (Knight / Pawn / Bishop / Rook / King)

inline constexpr std::array<uint64_t, 64> KNIGHT_ATTACKS = []() {
  int move_idx[8] = {6, -6, 10, -10, 15, -15, 17, -17};
  int new_row[8] = {1, -1, 1, -1, 2, -2, 2, -2};
  std::array<uint64_t, 64> table{};
  for (int i = 0; i < 64; i++) {
    uint64_t temp = 0ULL;
    for (int j = 0; j < 8; j++) {
      int move = move_idx[j];
      int target = move + i;
      if (target > 63 || target < 0) {
        continue;
      }
      if (target / 8 != (i / 8) + new_row[j]) {
        continue;
      }

      temp |= (1ULL << target);
    }
    table[i] = temp;
  }
  return table;
}();

inline constexpr std::array<uint8_t, 64> KNIGHT_ATTACK_COUNT = []() {
  std::array<uint8_t, 64> table{};
  for (int sq = 0; sq < 64; sq++) {
    Bitboard attacks = KNIGHT_ATTACKS[sq];
    int count = __builtin_popcountll(attacks);
    table[sq] = count;
  }
  return table;
}();

inline constexpr std::array<uint64_t, 64> KING_ATTACKS = []() {
  int moves_idx[8] = {-7, -8, -9, -1, 1, 7, 8, 9};
  int new_row[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
  std::array<uint64_t, 64> table{};
  for (int j = 0; j < 64; j++) {
    uint64_t temp = 0ULL;
    for (int i = 0; i < 8; i++) {
      int move = moves_idx[i];
      int target = move + j;
      if (target > 63 || target < 0) {
        continue;
      }
      if ((target) / 8 != (j / 8) + new_row[i]) {
        continue;
      }
      temp |= (1ULL << target);
    }
    table[j] = temp;
  }
  return table;
}();

inline constexpr std::array<std::array<uint64_t, 64>, 2> PAWN_ATTACKS = []() {
  std::array<std::array<uint64_t, 64>, 2> table{};
  int move_idx[2] = {7, 9};
  for (int i = 0; i < 2; i++) {
    int sign = i == 0 ? 1 : -1;
    for (int sq = 0; sq < 64; sq++) {
      uint64_t temp = 0ULL;
      for (int m : move_idx) {
        int target = sq + sign * m;
        int row1 = sq / 8;
        if (target > 63 || target < 0) {
          continue;
        }
        int row2 = target / 8;
        if (row1 != row2 + (-1 * sign)) {
          continue;
        }
        temp |= (1ULL << target);
      }
      table[i][sq] = temp;
    }
  }
  return table;
}();
inline constexpr std::array<std::array<uint64_t, 64>, 2> PASSED_MASK = []() {
  std::array<std::array<uint64_t, 64>, 2> table{};
  Bitboard temp = 0ULL;
  for (int c = 0; c < 2; c++) {
    int sign = c == 0 ? 1 : -1;
    for (int sq = 0; sq < 64; sq++) {
      temp = 0ULL;
      for (int i = 1; i < 7; i++) {
        int target = (sq + sign * 8 * i);
        if (target >= 0 && target <= 63) {
          temp |= (1ULL << target);
          if (target % 8 > 0)
            temp |= (1ULL << (target - 1));
          if (target % 8 < 7)
            temp |= (1ULL << (target + 1));
        }
      }
      table[c][sq] = temp;
    }
  }
  return table;
}();
inline constexpr std::array<uint64_t, 64> ROOK_LINES = []() {
  std::array<uint64_t, 64> table{};
  for (int sq = 0; sq < 64; sq++) {
    uint64_t temp = 0ULL;

    int rowstart = (sq / 8) * 8;
    int col = sq % 8;
    for (int i = 1; i <= 6; i++) {
      temp |= (1ULL << (rowstart + i));
      temp |= (1ULL << (col + 8 * i));
    }
    temp &= ~(1ULL << sq);
    table[sq] = temp;
  }
  return table;
}();

inline constexpr std::array<uint64_t, 64> BISHOP_LINES = []() {
  std::array<uint64_t, 64> table{};
  for (int sq = 0; sq < 64; sq++) {
    Bitboard temp = 0ULL;
    int col = sq % 8;
    int row = sq / 8;
    int top_l = sq - 9 * std::min(row, col);
    int bot_l = sq + 7 * (std::min(7 - row, col));
    int top_r = sq - 7 * std::min(row, 7 - col);
    int bot_r = sq + 9 * (std::min(7 - row, 7 - col));
    for (int i = top_l + 9; i < bot_r; i += 9) {
      temp |= (1ULL << i);
    }
    for (int j = top_r + 7; j < bot_l; j += 7) {
      temp |= (1ULL << j);
    }
    temp &= ~(1ULL << sq);
    table[sq] = temp;
  }
  return table;
}();

// Bruteforce for rook / Bishop attacks

inline Bitboard calc_bishop_attacks(int sq, Bitboard blocks) {
  Bitboard attacks = 0ULL;
  int col = sq % 8;
  int row = sq / 8;
  int top_l = sq - 9 * std::min(row, col);
  int bot_l = sq + 7 * (std::min(7 - row, col));
  int top_r = sq - 7 * std::min(row, 7 - col);
  int bot_r = sq + 9 * (std::min(7 - row, 7 - col));

  for (int gtr = sq - 7; gtr >= top_r; gtr -= 7) {
    Bitboard temp = (1ULL << (gtr));
    attacks |= temp;
    if (blocks & temp) {
      break;
    }
  }
  for (int gtl = sq - 9; gtl >= top_l; gtl -= 9) {
    Bitboard temp = 1ULL << (gtl);
    attacks |= temp;
    if (blocks & temp)
      break;
  }

  for (int gbr = sq + 9; gbr <= bot_r; gbr += 9) {
    Bitboard temp = 1ULL << (gbr);
    attacks |= temp;
    if (blocks & temp)
      break;
  }

  for (int gbl = sq + 7; gbl <= bot_l; gbl += 7) {
    Bitboard temp = 1ULL << (gbl);
    attacks |= temp;
    if (blocks & temp)
      break;
  }
  return attacks;
}

inline Bitboard calc_rook_attacks(int sq, Bitboard blocks) {
  Bitboard attacks = 0ULL;
  int col = sq % 8;
  int row = sq / 8;

  for (int gr = 1; gr <= 7 - col; gr++) {
    Bitboard temp = (1ULL << (sq + gr));
    attacks |= temp;
    if (blocks & temp) {
      break;
    }
  }
  for (int gl = 1; gl <= col; gl++) {
    Bitboard temp = 1ULL << (sq - gl);
    attacks |= temp;
    if (blocks & temp)
      break;
  }

  for (int gu = 1; gu <= 7 - row; gu++) {
    Bitboard temp = 1ULL << (sq + gu * 8);
    attacks |= temp;
    if (blocks & temp)
      break;
  }

  for (int gd = 1; gd <= row; gd++) {
    Bitboard temp = 1ULL << (sq - gd * 8);
    attacks |= temp;
    if (blocks & temp)
      break;
  }
  return attacks;
}

// Helper + Magic functions

inline Bitboard blocker_layout(int combo_id, Bitboard mask) {
  Bitboard blockers = 0ULL;
  int bit_index = 0;
  while (mask) {
    int sq = __builtin_ctzll(mask);

    if (combo_id & (1 << bit_index)) {
      blockers |= (1ULL << sq);
    }

    mask &= mask - 1;
    bit_index++;
  }
  return blockers;
}

inline uint64_t random_sparse_u64(std::mt19937_64 &rng) {
  return rng() & rng() & rng();
}

inline void get_magic_numbers(bool is_bishop) {
  const int shift = is_bishop ? 55 : 52;
  std::mt19937_64 rng(1070372ULL);
  for (int sq = 0; sq < 64; sq++) {
    Bitboard mask = is_bishop ? BISHOP_LINES[sq] : ROOK_LINES[sq];
    int num_bits = __builtin_popcountll(mask);
    int num_combos = 1 << num_bits;

    // create all moves
    std::array<uint64_t, 4096> blockers{};
    std::array<uint64_t, 4096> attacks{};

    for (int combo_id = 0; combo_id < num_combos; combo_id++) {
      blockers[combo_id] = blocker_layout(combo_id, mask);
      attacks[combo_id] = is_bishop
                              ? calc_bishop_attacks(sq, blockers[combo_id])
                              : calc_rook_attacks(sq, blockers[combo_id]);
    }

    while (true) {
      uint64_t magic_int = random_sparse_u64(rng);

      if (__builtin_popcountll((mask * magic_int) & 0xFF00000000000000ULL) <
          6) {
        continue;
      }

      std::array<Bitboard, 4096> used_table{};
      std::array<bool, 4096> occupied{};
      bool collision = false;

      for (int combo_id = 0; combo_id < num_combos; combo_id++) {
        uint64_t hash = (blockers[combo_id] * magic_int) >> shift;

        if (!occupied[hash]) {
          occupied[hash] = true;
          used_table[hash] = attacks[combo_id];
        } else if (used_table[hash] != attacks[combo_id]) {
          collision = true;
          break;
        }
      }

      if (!collision) {
        if (is_bishop) {
          BISHOP_MAGICS[sq] = magic_int;
          for (int i = 0; i < 512; i++) {
            BISHOP_ATTACKS[sq][i] = used_table[i];
          }
        } else {
          ROOK_MAGICS[sq] = magic_int;
          for (int i = 0; i < 4096; i++) {
            ROOK_ATTACKS[sq][i] = used_table[i];
          }
        }
        break;
      }
    }
  }
}

// Get poss moves for magic pieces

inline Bitboard get_rook_moves(int sq, Bitboard all_pieces) {
  Bitboard blocker = all_pieces & ROOK_LINES[sq];
  uint64_t hash = (blocker * ROOK_MAGICS[sq]) >> 52;
  return ROOK_ATTACKS[sq][hash];
}

inline Bitboard get_bishop_moves(int sq, Bitboard all_pieces) {
  Bitboard blocker = all_pieces & BISHOP_LINES[sq];
  uint64_t hash = (blocker * BISHOP_MAGICS[sq]) >> 55;
  return BISHOP_ATTACKS[sq][hash];
}

inline void fill_hashes() {
  for (int c = 0; c < 2; c++) {
    for (int p = 0; p < 6; p++) {
      for (int sq = 0; sq < 64; sq++) {
        piece_hashes[c][p][sq] = gen();
      }
    }
  }
  for (int ch = 0; ch < 64; ch++) {
    castle_hashes[ch] = gen();
  }
  for (int ep = 0; ep < 65; ep++) {
    ep_hashes[ep] = gen();
  }
  black_hash = gen();
}

inline uint64_t get_hash(const Board &board) {
  uint64_t hash = 0;
  for (int c = 0; c < 2; c++) {
    for (int p = 0; p < 6; p++) {
      Bitboard bb = board.pieces[c][p];
      while (bb) {
        int sq = __builtin_ctzll(bb);
        hash ^= piece_hashes[c][p][sq];
        bb &= bb - 1;
      }
    }
  }
  Bitboard c = board.castlers;
  while (c) {
    hash ^= castle_hashes[__builtin_ctzll(c)];
    c &= c - 1;
  }
  if (board.whoseTurn == BLACK) {
    hash ^= black_hash;
  }
  hash ^= ep_hashes[board.ep_sq];
  return hash;
}