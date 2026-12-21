#include "fl_platform.h"

namespace nmfl {

namespace {
uint32_t g_now_ms = 0;
}  // namespace

void fl_set_millis(uint32_t now_ms) { g_now_ms = now_ms; }

uint32_t get_millisecond_timer() { return g_now_ms; }

// colorutils.cpp (blur2d/blurRows/blurColumns) expects XY() from the sketch for 2D matrices. The garland is 1D,
// these functions are never called; the Arduino build of the original dropped them at link time.
uint16_t XY(uint8_t /*x*/, uint8_t /*y*/) { return 0; }

}  // namespace nmfl
