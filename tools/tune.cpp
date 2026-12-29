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

double material_eval(std::array<int, 5> arr, std::array<double, 5> value) {
  double eval = 0;
  for (int i = 0; i < 5; i++) {
    eval += arr[i] * value[i];
  }
  return eval;
}

double avg_error(std::vector<Sample> &s, std::array<double, 5> arr) {
  double error = 0;
  for (const Sample &s : s) {
    double p = sigmoid(material_eval(s.pieces, arr));
    error += (s.result - p) * (s.result - p);
  }
  return error / s.size();
}

int main() {
  std::array<double, 5> values = {67, 48, 500, 400, 620};

  get_magic_numbers(true);
  get_magic_numbers(false);

  std::vector<Sample> train;
  std::vector<Sample> test;

  load_samples("selfplay/gen0.pgn", 30000, train, test);

  for (int round = 1; round < 100; round++) {
    double error = 0;
    for (int i = 0; i < train.size(); i++) {
      std::array<double, 5> sum{};
      Sample &s = train[i];
      double eval = material_eval(s.pieces, values);
      double p = sigmoid(eval);
      double push = (s.result - p) * p * (1 - p);

      for (int j = 0; j < 5; j++) {
        sum[j] += push * s.pieces[j];
      }
      for (int i = 0; i < 5; i++) {
        values[i] += 1000 * sum[i] / train.size();
      }
    }
    double avgError = avg_error(train, values);
    std::cout << "Average Error after: " << round << " rounds: " << avgError
              << std::endl;
  }
  for (int v : values) {
    std::cout << v << std::endl;
  }
}
