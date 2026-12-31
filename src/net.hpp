#include <fstream>

const int HIDDEN = 128;
inline float hidden_weights[768][HIDDEN];
inline float hidden_bias[HIDDEN];
inline float output_weights[HIDDEN];
inline float output_bias;

inline bool load_net(const char *path) {
  std::ifstream file(path, std::ios::binary);
  file.read((char *)hidden_weights, sizeof(hidden_weights));
  file.read((char *)hidden_bias, sizeof(hidden_bias));
  file.read((char *)output_weights, sizeof(output_weights));
  file.read((char *)&output_bias, sizeof(output_bias));
  return bool(file);
}