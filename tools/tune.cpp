#include "../src/attacks.hpp"
#include "../src/board.h"
#include "../src/movegen.h"
#include "parser.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>

double sigmoid(double eval) {
  return 1.0 / (1.0 + std::pow(10.0, -eval / 450.0));
}

double table_eval(const Sample &s, std::vector<double> &table) {
  double eval = s.base;
  double mg = s.mg, eg = 1 - s.mg;
  for (int i : s.white) {
    eval += mg * table[i] + eg * table[384 + i];
  }
  for (int i : s.black) {
    eval -= mg * table[i] + eg * table[384 + i];
  }
  return eval;
}

double avg_error(std::vector<Sample> &s, std::vector<double> &table) {
  double error = 0;
  for (const Sample &s : s) {
    double p = sigmoid(table_eval(s, table));
    error += (s.result - p) * (s.result - p);
  }
  return error / s.size();
}

int main() {
  std::vector<double> table(768, 0.0);

  get_magic_numbers(true);
  get_magic_numbers(false);

  std::vector<Sample> train;
  std::vector<Sample> test;

  load_samples("selfplay/gen1.pgn", 30000, train, test);
  load_samples("selfplay/gen0.pgn", 30000, train, test);
  load_samples("selfplay/gen2.pgn", 30000, train, test);

  for (int round = 1; round <= 500; round++) {
    std::vector<double> sum(768, 0.0);
    for (int i = 0; i < train.size(); i++) {
      Sample &s = train[i];
      double eval = table_eval(s, table);
      double p = sigmoid(eval);
      double push = (s.result - p) * p * (1 - p);

      for (int i : s.white) {
        sum[i] += push * s.mg;
        sum[384 + i] += push * (1 - s.mg);
      }
      for (int i : s.black) {
        sum[i] -= push * s.mg;
        sum[384 + i] -= push * (1 - s.mg);
      }
    }
    for (int i = 0; i < table.size(); i++) {
      table[i] += 10000 * (sum[i] / train.size() - 1e-7 * table[i]);
    }
    double avgError = avg_error(train, table);
    std::cout << "Average train Error after: " << round
              << " rounds: " << avgError << std::endl;
    avgError = avg_error(test, table);
    std::cout << "Average test Error after: " << round
              << " rounds: " << avgError << std::endl;
  }

  std::ofstream out("src/tables.h");
  out << "#pragma once\nconst int TABLE[768] = {\n";
  for (int i = 0; i < 768; i++) {
    out << std::lround(table[i]) << ", ";
    if (i % 8 == 7)
      out << "\n";
  }
  out << "};\n";
}
