// Shared arguments of the reference (tests/reference/ref_runner) and port (tests/host/port_runner) runs.
// With the same arguments, both runners must produce a byte-for-byte identical snapshot file.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

struct RunArgs {
  int mode = -1;               // --mode N: fixed effect, demo off
  int demo = 2;                // --demo D (1..4), if --mode is not given
  std::string my = "0,1,2,4,5,9,10,11,14,16,17,18,19,21,22,28,30,32,34,36,37,38";  // --my
  uint16_t seed = 4832;        // --seed
  uint32_t ms = 60000;         // --ms: simulation duration
  uint32_t sample = 10;        // --sample: snapshot every N ms (a multiple of 10)
  uint16_t leds = 200;         // --leds
  int change = 1;              // --change 0|1 (CHANGE_ON)
  int spark = 4;               // --spark 0..4 (CHANGE_SPARK)
  int change_time = 7;         // --change-time (CHANGE_TIME, s)
  int demo_time = 120;         // --demo-time (DEMO_TIME, s)
  int direct_time = 20;        // --direct-time (DIRECT_TIME, s)
  int palette_time = 40;       // --palette-time (PALETTE_TIME, s)
  int palette_speed = 48;      // --palette-speed (PALETTE_SPEED)
  int glitter = 1;             // --glitter 0|1
  int background = 1;          // --background 0..3 (0 off, 1 blue, 2 green, 3 red)
  int candle = 0;              // --candle 0|1
  int run_fire = 0;            // --run-fire 0|1 (RUNNING_FIRE)
  int blackstart = 1;          // --blackstart 0|1 (BLACKSTART)
  std::string out;             // --out file
};

// Numbers 0..121 separated by commas; the rest is dropped. A simple parse without a report, for the runners.
inline std::vector<uint8_t> runner_parse_list(const std::string &text) {
  std::vector<uint8_t> v;
  size_t i = 0;
  while (i < text.size()) {
    size_t j = text.find(',', i);
    if (j == std::string::npos) j = text.size();
    std::string tok = text.substr(i, j - i);
    if (!tok.empty()) v.push_back(static_cast<uint8_t>(std::atoi(tok.c_str())));
    i = j + 1;
  }
  return v;
}

inline RunArgs parse_run_args(int argc, char **argv) {
  RunArgs a;
  for (int i = 1; i + 1 < argc; i += 2) {
    const char *k = argv[i];
    const char *v = argv[i + 1];
    if (!std::strcmp(k, "--mode")) a.mode = std::atoi(v);
    else if (!std::strcmp(k, "--demo")) a.demo = std::atoi(v);
    else if (!std::strcmp(k, "--my")) a.my = v;
    else if (!std::strcmp(k, "--seed")) a.seed = static_cast<uint16_t>(std::atoi(v));
    else if (!std::strcmp(k, "--ms")) a.ms = static_cast<uint32_t>(std::strtoul(v, nullptr, 10));
    else if (!std::strcmp(k, "--sample")) a.sample = static_cast<uint32_t>(std::strtoul(v, nullptr, 10));
    else if (!std::strcmp(k, "--leds")) a.leds = static_cast<uint16_t>(std::atoi(v));
    else if (!std::strcmp(k, "--change")) a.change = std::atoi(v);
    else if (!std::strcmp(k, "--spark")) a.spark = std::atoi(v);
    else if (!std::strcmp(k, "--change-time")) a.change_time = std::atoi(v);
    else if (!std::strcmp(k, "--demo-time")) a.demo_time = std::atoi(v);
    else if (!std::strcmp(k, "--direct-time")) a.direct_time = std::atoi(v);
    else if (!std::strcmp(k, "--palette-time")) a.palette_time = std::atoi(v);
    else if (!std::strcmp(k, "--palette-speed")) a.palette_speed = std::atoi(v);
    else if (!std::strcmp(k, "--glitter")) a.glitter = std::atoi(v);
    else if (!std::strcmp(k, "--background")) a.background = std::atoi(v);
    else if (!std::strcmp(k, "--candle")) a.candle = std::atoi(v);
    else if (!std::strcmp(k, "--run-fire")) a.run_fire = std::atoi(v);
    else if (!std::strcmp(k, "--blackstart")) a.blackstart = std::atoi(v);
    else if (!std::strcmp(k, "--out")) a.out = v;
    else {
      std::fprintf(stderr, "unknown argument: %s\n", k);
      std::exit(2);
    }
  }
  return a;
}

// Snapshot output: a sequence of frames of leds*3 bytes (r, g, b).
class FrameWriter {
 public:
  explicit FrameWriter(const std::string &path) : f_(std::fopen(path.c_str(), "wb")) {
    if (!f_) {
      std::fprintf(stderr, "cannot open %s\n", path.c_str());
      std::exit(2);
    }
  }
  ~FrameWriter() { std::fclose(f_); }
  void write(const uint8_t *rgb, size_t n) { std::fwrite(rgb, 1, n, f_); }

 private:
  FILE *f_;
};
