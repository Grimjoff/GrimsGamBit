#include "board.h"

std::string convertbb(int sq) {
  char file = 'a' + sq % 8;
  int rank = 8 - sq / 8;

  return std::string(1, file) + std::to_string(rank);
};

int convertTObb(std::string input) {
  int col = input[0] - 'a';
  int row = 8 - (input[1] - '0');
  return row * 8 + col;
}
const char *PIECE_NAMES[] = {"Knight", "Rook",  "Bishop",
                             "King",   "Queen", "Pawn"};

void print_best_move(Move move) {
  std::string to = convertbb(move.to);
  std::string from = convertbb(move.from);
  if (move.promo != PAWN) {
    std::cout << "Move " << PIECE_NAMES[move.piece] << " from " << from
              << " to " << to << " and promote it to a "
              << PIECE_NAMES[move.promo] << std::endl;
  } else {
    std::cout << "Move " << PIECE_NAMES[move.piece] << " from " << from
              << " to " << to << std::endl;
  }
}

void print_board(Board &board) {
  Bitboard allpieces = 0;
  for (const auto &side : board.pieces) {
    for (Bitboard bb : side)
      allpieces |= bb; // bit OR
  }

  for (int sq = 0; sq < 64; sq++) {
    if ((allpieces >> sq) & 1) {
      std::cout << 1;
    } else {
      std::cout << 0;
    }
    if (sq % 8 == 7) {
      std::cout << std::endl;
    }
  }
}

void print_bb(Bitboard board) {
  for (int sq = 0; sq < 64; sq++) {
    if ((board >> sq) & 1) {
      std::cout << 1;
    } else {
      std::cout << 0;
    }
    if (sq % 8 == 7) {
      std::cout << std::endl;
    }
  }
}
// Default Input : rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR
void setup(Board &board, std::string_view pieces) {
  int sq = 0;

  for (char i : pieces) {
    if (i == ' ') {
      break;
    }
    if (i == '/') {
      continue;
    } else if (std::isdigit(i)) {
      sq += i - '0';
    } else {
      Color c = (i >= 'a') ? BLACK : WHITE;
      Piece pt = PAWN;

      switch (i | 32) {
      case 'r':
        pt = ROOK;
        break;
      case 'n':
        pt = KNIGHT;
        break;
      case 'k':
        pt = KING;
        break;
      case 'q':
        pt = QUEEN;
        break;
      case 'p':
        pt = PAWN;
        break;
      case 'b':
        pt = BISHOP;
        break;
      }

      board.pieces[c][pt] |= (1ULL << sq);
      board.occupied[c] |= (1ULL << sq);
      board.all |= (1ULL << sq);
      sq++;
    }
  }
}

Move make_move_wrapper(std::string input) {
  Piece piece;
  Move move;
  switch (input[0]) {
  case 'r':
    piece = ROOK;
    break;
  case 'k':
    piece = KING;
    break;
  case 'q':
    piece = QUEEN;
    break;
  case 'n':
    piece = KNIGHT;
    break;
  case 'p':
    piece = PAWN;
    break;
  case 'b':
    piece = BISHOP;
    break;
  }
  int from = convertTObb(input.substr(1, 2));
  int to = convertTObb(input.substr(3, 4));
  move = {from, to, piece};
  return move;
}