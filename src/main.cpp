#include "attacks.hpp"
#include "board.h"
#include "movegen.h"
#include "net.hpp"
#include "search.h"
#include "uci.h"
#include <cstdint>
#include <iostream>

void perft_check(Board &board, int depth) {
  for (int i = 1; i <= depth; i++) {
    uint64_t perft = get_perft_rec(board, i);
    std::cout << "Output for " << i << " moves " << perft << std::endl;
  }
}

int main(int argc, char **argv) {
  if (argc > 1 && std::string(argv[1]) == "random")
    random_moves = 8;
  get_magic_numbers(false); // rooks
  get_magic_numbers(true);  // bishops
  fill_hashes();
  if (!load_net("./selfplay/net.bin")) {
    std::cerr << "Neural Net loading failed.";
    return 1;
  }
  uci_loop();
};