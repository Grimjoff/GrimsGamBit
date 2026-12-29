#include "board.h"
#include "attacks.hpp"
#include "movegen.h"
#include <string>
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
Piece getPiece(char c) {
  switch (c) {
  case 'R':
    return ROOK;
  case 'K':
    return KING;
  case 'Q':
    return QUEEN;
  case 'N':
    return KNIGHT;
  case 'B':
    return BISHOP;
  default:
    return PAWN;
  }
}
Move make_move_wrapper(Board &board, std::string input) {
  while (input.back() == '+' || input.back() == '#')
    input.pop_back();

  MoveList list;
  fill_all_moves(board, list);
  for (int i = 0; i < list.count; i++) {
    if (unwrap_move(board, list.moves[i]) == input + " ")
      return list.moves[i];
  }
  return {-1, -1, PAWN};
}

std::string getSymbol(Piece p) {
  std::string piece = "";
  switch (p) {
  case ROOK:
    piece = 'R';
    break;
  case KNIGHT:
    piece = 'N';
    break;
  case KING:
    piece = 'K';
    break;
  case QUEEN:
    piece = 'Q';
    break;
  case BISHOP:
    piece = 'B';
    break;
  case PAWN:
    break;
  }
  return piece;
}

std::string get_overlap(Board &board, Move move) {
  Color us = board.whoseTurn;
  bool overlap = false, same_col = false, same_row = false;
  MoveList list;
  fill_all_moves(board, list);

  for (int i = 0; i < list.count; i++) {
    Move &m = list.moves[i];
    if (m.piece != move.piece || m.to != move.to || m.from == move.from)
      continue;
    Board temp_board = board;
    make_move(temp_board, m.from, m.to, m.piece);
    if (is_square_attacked(temp_board,
                           __builtin_ctzll(temp_board.pieces[us][KING]),
                           opposite(us))) {
      continue;
    }
    overlap = true;
    if (m.from % 8 == move.from % 8)
      same_col = true;
    if (m.from / 8 == move.from / 8)
      same_row = true;
  }

  std::string from = convertbb(move.from);
  if (!overlap)
    return "";
  if (!same_col)
    return from.substr(0, 1); // Nbd2
  if (!same_row)
    return from.substr(1, 1); // R1e2
  return from;                // Qh4e1
}
std::string unwrap_move(Board &board, Move move) {
  Color us = board.whoseTurn;
  bool isCapture = false;
  Piece piece = move.piece;
  // normal capture
  if ((board.occupied[!us] >> move.to) & 1) {
    isCapture = true;
  }
  // en passant capture
  if (piece == PAWN && move.from % 8 != move.to % 8)
    isCapture = true;

  std::string pieceWritten = getSymbol(piece);

  if (piece == KING) {
    if (move.to - move.from == 2) {
      return "O-O ";
    }
    if (move.to - move.from == -2) {
      return "O-O-O ";
    }
  }
  if (piece == PAWN && isCapture) {
    pieceWritten = convertbb(move.from).substr(0, 1);
  }

  if (piece == KNIGHT || piece == ROOK || piece == QUEEN) {
    if (piece != PAWN && piece != KING) {
      pieceWritten += get_overlap(board, move);
    }
  }
  return (pieceWritten + (isCapture ? "x" : "") + convertbb(move.to) +
          (move.promo != PAWN ? "=" + getSymbol(move.promo) : "") + " ");
}

std::string move_to_uci(Move move) {
  std::string s = convertbb(move.from) + convertbb(move.to);
  switch (move.promo) {
  case QUEEN:
    s += 'q';
    break;
  case ROOK:
    s += 'r';
    break;
  case BISHOP:
    s += 'b';
    break;
  case KNIGHT:
    s += 'n';
    break;
  default:
    break;
  }
  return s;
}

std::string game_result(Board &board) {
  std::string mate = "";
  Color us = board.whoseTurn;
  int us_king = __builtin_ctzll(board.pieces[us][KING]);

  if (!has_legal_move(board)) {
    if (is_square_attacked(board, us_king, opposite(us))) {
      return (mate + (us == WHITE ? "0-1" : "1-0"));
    }
  }
  std::string unfinished = " *";
  return unfinished;
}