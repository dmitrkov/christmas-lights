#include "gallery.h"

#include <algorithm>
#include <cmath>

#include "colors.h"

namespace notamesh {

using namespace nmfl;

static constexpr const char *kSeparators = ", \t\r\n";

std::string fit_items(const std::string &items, size_t max) {
  if (items.size() <= max) return items;
  const size_t end = items.find_last_of(kSeparators, max);
  return end == std::string::npos ? "" : items.substr(0, end);
}

uint16_t gallery_frame_ms(const GalleryEffect &effect, uint8_t speed) {
  if (effect.night) return effect.step * 100;
  return std::lrint(effect.step * 100 / std::pow(2.0f, (std::min<int>(speed, 100) - 50) / 25.0f));
}

bool Gallery::Item::find() {
  if (find_gallery(name, &effect, &palette)) return true;
  effect = nullptr;
  clip = gallery::find_clip(name.compare(0, 3, "my:") == 0 ? name.substr(3) : name);
  return clip != nullptr;
}

std::vector<Gallery::Item> Gallery::first() {
  Item item{"my:snow"};
  item.find();
  return {item};
}

void Gallery::begin(uint16_t max_leds, uint32_t now_ms) {
  leds_.assign(max_leds, CRGB(0));
  frame_from_ms_ = shown_from_ms_ = now_ms;
}

bool Gallery::play(const std::string &items, uint32_t interval_s, std::string *rejected) {
  std::vector<Item> list;
  for (size_t from = items.find_first_not_of(kSeparators); from != std::string::npos;) {
    const size_t to = std::min(items.find_first_of(kSeparators, from), items.size());
    Item item{items.substr(from, to - from)};
    if (item.find())
      list.push_back(item);
    else
      reject(item.name, rejected);
    from = items.find_first_not_of(kSeparators, to);
  }
  if (list.empty()) return false;
  items_ = std::move(list);
  interval_ms_ = interval_s * 1000;
  switch_to(0);
  return true;
}

void Gallery::switch_to(size_t index) {
  index_ = index;
  next_.item = items_[index];
  next_.rendered = 0;  // the memory of an unfinished loop goes to the new one
  timing_ = false;
}

void Gallery::restart(bool at_once) {
  // No new list: the same picture, it is already drawn
  if (!next_.item.known()) next_ = std::move(shown_);
  shown_ = {};
  at_once_ = at_once;
  timing_ = false;
}

void Gallery::Loop::work() {
  if (frames.empty()) frames.assign(kGalleryFrames * kCurtainLeds, CRGB(0));
  const uint8_t frame = rendered / kCurtainSize, x = rendered % kCurtainSize;
  CRGB *out = &frames[frame * kCurtainLeds + x * kCurtainSize];
  for (uint8_t y = 0; y < kCurtainSize; y++) out[y] = gallery_pixel(*item.effect, *item.palette, frame, x, y);
  rendered++;
}

void Gallery::work() {
  if (!started()) return;
  if (next_.busy())
    next_.work();
  else if (shown_.busy())
    shown_.work();
}

bool Gallery::ready(uint32_t now_ms) {
  if (!next_.busy()) return true;
  if (!timing_) {
    timing_ = true;
    counted_from_ = next_.rendered;
    counted_from_ms_ = now_ms;
  }
  if (next_.rendered < kCurtainSize) return false;
  if (at_once_) return true;
  const uint32_t counted = next_.rendered - counted_from_;
  if (counted == 0) return false;
  // The rest at the measured pace plus a quarter in reserve, against the time until the last frame of the loop. The frames between
  // are in time too: both the showing and the drawing go at an even pace.
  const uint32_t left = kGalleryFrames * kCurtainSize - next_.rendered;
  const uint64_t needed_ms = static_cast<uint64_t>(now_ms - counted_from_ms_) * left * 5 / (4 * counted);
  return needed_ms <= (kGalleryFrames - 1u) * gallery_frame_ms(*next_.item.effect, speed_);
}

uint8_t Gallery::steps() const { return shown_.item.clip ? shown_.item.clip->count : kGalleryFrames; }

uint16_t Gallery::step_ms() const {
  const Item &item = shown_.item;
  return item.clip ? item.clip->steps[at_].ticks * 10 : gallery_frame_ms(*item.effect, speed_);
}

bool Gallery::draw(uint8_t step) {
  CRGB grid[kCurtainLeds];
  const CRGB *from = grid;
  if (const gallery::Clip *clip = shown_.item.clip) {
    gallery::draw_clip(*clip, step, grid);
  } else {
    if (shown_.rendered < (step + 1) * kCurtainSize) return false;
    from = &shown_.frames[step * kCurtainLeds];
  }
  const uint16_t n = std::min<uint16_t>({num_leds_, static_cast<uint16_t>(leds_.size()), kCurtainLeds});
  std::copy(from, from + n, leds_.begin());
  std::fill(leds_.begin() + n, leds_.end(), CRGB(0));
  return true;
}

bool Gallery::tick(uint32_t now_ms) {
  const bool waiting = next_.item.known();
  if (waiting && ready(now_ms)) {
    shown_ = std::move(next_);
    next_ = {};
    at_once_ = false;
    switched_ = true;
    at_ = 0;
    frame_from_ms_ = shown_from_ms_ = now_ms;
    draw(0);
    if (on_item_) on_item_(item());
    return true;
  }
  if (entering()) return false;
  if (!waiting && interval_ms_ > 0 && items_.size() > 1 && now_ms - shown_from_ms_ >= interval_ms_) {
    switch_to((index_ + 1) % items_.size());
    return false;
  }
  const uint32_t period = step_ms(), passed = now_ms - frame_from_ms_;
  if (passed < period) return false;
  const uint8_t next = (at_ + 1) % steps();
  if (!draw(next)) return false;  // the board is late with this frame
  at_ = next;
  frame_from_ms_ = passed < 2 * period ? frame_from_ms_ + period : now_ms;
  return true;
}

}  // namespace notamesh
