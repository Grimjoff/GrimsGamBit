#include "board.h"
#include "movegen.h"
#include "net.hpp"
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
  acc_fill(board);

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
    int wtime = 0, btime = 0, winc = 0, binc = 0;
    int movetime = 0, movestogo = 0, depth = 30;
    std::string word;

    if (cmd == "uci") {
      std::cout << "id name GrimsGamBit\nid author Grimjoff\nuciok"
                << std::endl;
    } else if (cmd == "isready") {
      std::cout << "readyok" << std::endl;
    } else if (cmd == "position") {
      set_position(board, ss);
    } else if (cmd == "eval") {
      std::cout << "old " << eval(board) << " net " << eval_net(board)
                << std::endl;
    } else if (cmd == "go") {
      while (ss >> word) {
        if (word == "wtime")
          ss >> wtime;
        else if (word == "btime")
          ss >> btime;
        else if (word == "winc")
          ss >> winc;
        else if (word == "binc")
          ss >> binc;
        else if (word == "movetime")
          ss >> movetime;
        else if (word == "movestogo")
          ss >> movestogo;
        else if (word == "depth")
          ss >> depth;
      }
      float my_time = board.whoseTurn == WHITE ? wtime : btime;
      float my_inc = board.whoseTurn == WHITE ? winc : binc;
      float ms;
      if (movetime > 0) {
        ms = movetime;
      } else if (my_time > 0) {
        int moves = movestogo > 0 ? std::min(movestogo + 1, 30) : 30;
        ms = my_time / moves + my_inc;
        ms = std::min(ms, my_time / 4);
        ms = std::max(ms, (float)5);
      } else {
        ms = 3000;
      }
      time_limit = ms / 1000.0;

      Move best_move;
      if ((int)history.size() <= random_moves) {
        best_move = random_move(board);
      } else {
        best_move = find_best_move(board, std::min(depth, 30));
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
