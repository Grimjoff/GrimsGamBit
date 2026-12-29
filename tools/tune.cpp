#include "../src/attacks.hpp"
#include "../src/board.h"
#include "../src/movegen.h"
#include "parser.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>

double sigmoid(double eval) {
  return 1.0 / (1.0 + std::pow(10.0, -eval / 400.0));
}

double material_eval(std::array<int, 5> arr) {
  std::array<double, 5> value = {100, 300, 320, 450, 800};
  double eval = 0;
  for (int i = 0; i < 5; i++) {
    eval += arr[i] * value[i];
  }
  return eval;
}

int main() {

  get_magic_numbers(true);
  get_magic_numbers(false);

  std::vector<Sample> train;
  std::vector<Sample> test;

  load_samples("selfplay/gen0.pgn", 30000, train, test);
  double error = 0;
  for (int i = 0; i < train.size(); i++) {
    Sample &s = train[i];
    double eval = material_eval(s.pieces);
    double sig = sigmoid(eval);
    error += (s.result - sig) * (s.result - sig);
  }
  std::cout << "Average error of: " << (error / train.size()) << std::endl;
}
