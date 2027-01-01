#include "curtain.h"

#include <algorithm>

namespace notamesh {

using namespace nmfl;

void Curtain::select(CurtainEffect effect) {
  effect_ = effect;
  restart();
}

void Curtain::render(uint16_t n) {
  // Draw the whole grid even if there are more or fewer LEDs.
  CRGB grid[kCurtainLeds];
  curtain_frame(effect_, step_, colors_.data(), colors_.size(), grid);
  std::copy(grid, grid + std::min(n, kCurtainLeds), leds_.begin());
}

}  // namespace notamesh
