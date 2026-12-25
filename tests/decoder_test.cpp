// Runs the decoder from arad-water-meter.yaml on made-up messages.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static std::string id_out;
static int counter_out;

static void decode(const std::vector<uint8_t> &x) {
  id_out.clear();
  counter_out = -1;
#include "decode.inc"
  id_out = meter;
  counter_out = counter;
}

// Manchester: 1 is sent as 01, 0 as 10
static std::vector<uint8_t> encode(const uint8_t *m) {
  std::vector<uint8_t> out(62);
  for (int i = 0; i < 248; i++) {
    const int k = i * 2 + ((m[i >> 3] >> (7 - (i & 7))) & 1);
    out[k >> 3] |= 0x80 >> (k & 7);
  }
  return out;
}

int main() {
  int failed = 0;
  srand(1);
  for (int counter = 0; counter < 256; counter++) {
    uint8_t m[31];
    for (auto &b : m) b = rand();
    m[1] = 0x12; m[2] = 0xAB; m[3] = 0x34; m[16] = counter;
    auto good = encode(m);
    decode(good);
    failed += id_out != "12AB34" || counter_out != counter;
    for (int i = 0; i < 480; i++) {  // one damaged chip must be refused
      auto bad = good;
      bad[i >> 3] ^= 0x80 >> (i & 7);
      decode(bad);
      failed += counter_out != -1;
    }
  }
  int noise = 0;
  for (int i = 0; i < 1000000; i++) {
    std::vector<uint8_t> x(62);
    for (auto &b : x) b = rand();
    decode(x);
    noise += counter_out != -1;
  }
  printf("failed checks: %d, noise accepted: %d in 1,000,000\n", failed, noise);
  return failed || noise;
}
