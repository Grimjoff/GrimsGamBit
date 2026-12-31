#include "../src/attacks.hpp"
#include "parser.h"

int main() {
  get_magic_numbers(true);
  get_magic_numbers(false);
  python_export("selfplay/gen3.pgn", "selfplay/gen3.bin");
  python_export("selfplay/gen2.pgn", "selfplay/gen2.bin");
  python_export("selfplay/gen1.pgn", "selfplay/gen1.bin");
  python_export("selfplay/gen0.pgn", "selfplay/gen0.bin");
}
