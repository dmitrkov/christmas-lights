// Smooth transition between effects: from the last frame on display to the new one.
#include <algorithm>
#include <cstdlib>
#include <vector>

#include "check.h"
#include "fade.h"

using namespace notamesh;
using nmfl::CRGB;

namespace {

const CRGB kOld(200, 0, 40), kNew(0, 100, 40);

void goes_from_old_frame_to_new() {
  Fade f;
  f.set_enabled(true);
  f.arm();
  CHECK(f.armed() && !f.active());
  f.begin({kOld}, 1000);
  CHECK(!f.armed() && f.active());
  f.advance(1000);
  CHECK(f.mix(0, kNew) == kOld);  // the first frame is still the old one
  int worst = 0;
  CRGB last = kOld;
  for (uint32_t t = 1020; f.active(); t += 20) {
    f.advance(t);
    const CRGB c = f.mix(0, kNew);
    for (int k = 0; k < 3; k++) worst = std::max(worst, std::abs(c[k] - last[k]));
    if (t == 1000 + kFadeMs / 2) CHECK(c == CRGB(100, 50, 40));
    CHECK(f.active() == (t < 1000 + kFadeMs));
    last = c;
  }
  CHECK(worst <= 2);
  CHECK(last == kNew);  // the last frame is the new one
}

// The original effects have a frame every 65-660 ms: between them the fade draws its own.
void asks_for_frames_of_its_own() {
  Fade f;
  f.set_enabled(true);
  CHECK(!f.due(5000));
  f.arm();
  CHECK(!f.due(5000));  // there was no new frame yet
  f.begin({kOld}, 5000);
  f.advance(5000);
  CHECK(!f.due(5019) && f.due(5020));
  f.advance(5020);
  CHECK(!f.due(5039) && f.due(5040));
}

void off_means_at_once() {
  Fade f;  // no fade until it is enabled: the garlands do not enable it
  f.arm();
  CHECK(!f.armed());
  f.set_enabled(true);
  f.arm();
  f.begin({kOld}, 0);
  f.arm();
  f.set_enabled(false);  // in the middle of a fade
  CHECK(!f.active() && !f.armed() && !f.due(1000));
}

// The light went off or the New Year show began: the old frame does not come back, and the next change is smooth again.
void cancel_forgets_old_frame() {
  Fade f;
  f.set_enabled(true);
  f.arm();
  f.begin({kOld}, 0);
  f.arm();
  f.cancel();
  CHECK(!f.active() && !f.armed() && !f.due(1000));
  f.arm();
  CHECK(f.armed());
}

void new_switch_during_fade_starts_over() {
  Fade f;
  f.set_enabled(true);
  f.arm();
  f.begin({kOld}, 0);
  f.advance(100);
  f.arm();
  CHECK(f.active() && f.armed());  // until there is a new frame, the old fade goes on
  f.begin({kNew}, 120);
  f.advance(120);
  CHECK(f.mix(0, kOld) == kNew);
}

void long_stall_and_overflow() {
  Fade f;
  f.set_enabled(true);
  f.arm();
  f.begin({kOld}, 0xFFFFFFF0u);
  f.advance(0xFFFFFFF0u);
  CHECK(f.due(0x10));
  f.advance(5000);  // a loop delay does not jump to the end
  CHECK(f.active() && f.mix(0, kNew).r > 180);
}

}  // namespace

int main() {
  RUN(goes_from_old_frame_to_new);
  RUN(asks_for_frames_of_its_own);
  RUN(off_means_at_once);
  RUN(cancel_forgets_old_frame);
  RUN(new_switch_during_fade_starts_over);
  RUN(long_stall_and_overflow);
  return TEST_EXIT_CODE();
}
