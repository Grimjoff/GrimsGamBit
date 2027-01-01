#include "../src/attacks.hpp"
#include "parser.h"

int main() {
  get_magic_numbers(true);
  get_magic_numbers(false);
  python_export("selfplay/gen4.pgn", "selfplay/gen4.bin");
}
