// Port run of notamesh through Engine: the counterpart of tests/reference/ref_runner.cpp with the same arguments.
#include <vector>

#include "engine.h"
#include "runner_args.h"

using namespace notamesh;

namespace {
constexpr uint16_t kMaxLeds = 300;  // as on the device: the strip is declared with headroom
}  // namespace

int main(int argc, char **argv) {
  RunArgs a = parse_run_args(argc, argv);
  Engine e;
  e.set_initial_num_leds(a.leds);
  e.set_my_modes(parse_my_modes(a.my, nullptr));
  e.set_demo_time_s(static_cast<uint16_t>(a.demo_time));
  e.set_change_on(a.change != 0);
  e.set_change_spark(static_cast<Spark>(a.spark));
  e.set_change_time_s(static_cast<uint8_t>(a.change_time));
  e.set_direct_time_s(static_cast<uint16_t>(a.direct_time));
  e.set_palette_time_s(static_cast<uint16_t>(a.palette_time));
  e.set_glitter(a.glitter != 0);
  e.set_background(static_cast<Background>(a.background));
  e.set_candles(a.candle != 0);
  e.set_running_fire_in_demo(a.run_fire != 0);
  e.set_blackstart(a.blackstart != 0);
  if (a.mode >= 0) {
    e.select_mode(static_cast<uint8_t>(a.mode));
  } else {
    e.set_demo_mode(static_cast<DemoMode>(a.demo));
    e.start_demo();
  }

  FrameWriter out(a.out);
  std::vector<uint8_t> rgb;
  e.begin(kMaxLeds, a.seed, 0);
  for (uint32_t t = 0; t <= a.ms; t += kLoopPeriodMs) {
    e.tick(t);
    if (t % a.sample == 0) {
      rgb.resize(e.num_leds() * 3);
      for (unsigned i = 0; i < e.num_leds(); ++i) {
        rgb[i * 3] = e.leds()[i].r;
        rgb[i * 3 + 1] = e.leds()[i].g;
        rgb[i * 3 + 2] = e.leds()[i].b;
      }
      out.write(rgb.data(), rgb.size());
    }
  }
  return 0;
}
