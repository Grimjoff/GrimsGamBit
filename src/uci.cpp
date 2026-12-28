#include "board.h"
#include "movegen.h"
#include "search.h"
#include <random>
#include <sstream>

int random_moves = 0;

Move random_move(Board &board) {

  static std::mt19937 gen(std::random_device{}());
  MoveList list, legal;
  fill_all_moves(board, list);
  Color us = board.whoseTurn;
  for (int i = 0; i < list.count; i++) {
    Move m = list.moves[i];
    Board temp_board = board;
    make_move(temp_board, m.from, m.to, m.piece, m.promo);
    int sq = __builtin_ctzll(temp_board.pieces[us][KING]);
    if (!is_square_attacked(temp_board, sq, opposite(us))) {
      legal.add(m);
    }
  }
  if (legal.count == 0) {
    return {-1, -1, PAWN};
  }
  return legal.moves[gen() % legal.count];
}

void set_position(Board &board, std::istringstream &ss) {
  board = Board(); // empty board
  history.clear();

  std::string word, pieces, side = "w", castling = "KQkq", ep = "-";
  ss >> word;
  if (word == "startpos") {
    pieces = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR";
  } else { // "fen"
    ss >> pieces >> side >> castling >> ep;
  }

  setup(board, pieces);
  board.whoseTurn = side == "w" ? WHITE : BLACK;
  if (ep != "-")
    board.ep_sq = convertTObb(ep);

  board.castlers = 0;
  for (char c : castling) {
    switch (c) {
    case 'K':
      board.castlers |= (1ULL << 60) | (1ULL << 63);
      break;
    case 'Q':
      board.castlers |= (1ULL << 60) | (1ULL << 56);
      break;
    case 'k':
      board.castlers |= (1ULL << 4) | (1ULL << 7);
      break;
    case 'q':
      board.castlers |= (1ULL << 4) | (1ULL << 0);
      break;
    }
  }
  history.push_back(board);

  while (ss >> word && word != "moves") {
  } // skips the two counters
  while (ss >> word) {
    int from = convertTObb(word.substr(0, 2));
    int to = convertTObb(word.substr(2, 2));

    MoveList list;
    fill_all_moves(board, list);
    for (int i = 0; i < list.count; i++) {
      Move m = list.moves[i];
      if (m.to != to) {
        continue;
      }
      if (m.from != from) {
        continue;
      }
      if (move_to_uci(m) != word)
        continue;

      make_move(board, from, to, m.piece, m.promo);
      history.push_back(board);
      break;
    }
  }
}

void uci_loop() {
  Board board;
  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream ss(line);
    std::string cmd;
    ss >> cmd;

    if (cmd == "uci") {
      std::cout << "id name GrimsGamBit\nid author Grimjoff\nuciok"
                << std::endl;
    } else if (cmd == "isready") {
      std::cout << "readyok" << std::endl;
    } else if (cmd == "position") {
      set_position(board, ss);
    } else if (cmd == "go") {
      Move best_move;
      if ((int)history.size() <= random_moves) {
        best_move = random_move(board);
      } else {
        best_move = find_best_move(board, 30);
      }
      std::string moveStr = move_to_uci(best_move);
      if (best_move.from == -1) {
        std::cout << "bestmove 0000" << std::endl;
      } else {
        std::cout << "bestmove " << moveStr << std::endl;
      }
    } else if (cmd == "quit") {
      break;
    }
  }
}
