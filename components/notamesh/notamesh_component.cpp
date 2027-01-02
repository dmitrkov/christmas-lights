#include "notamesh_component.h"

#include <esp_sntp.h>
#include <sys/time.h>

#include <algorithm>
#include <memory>

#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

#include "names.h"
#include "palettes.h"

namespace esphome {
namespace notamesh_esp {

static const char *const TAG = "notamesh";

// Milliseconds keep the boards in step with each other: RealTimeClock of ESPHome gives whole seconds only.
static int64_t utc_ms() {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  return static_cast<int64_t>(tv.tv_sec) * 1000 + tv.tv_usec / 1000;
}

// The picture of the strip in flash.
struct StoredPicture {
  static constexpr uint16_t MAX_DOTS = 300;
  uint16_t count;
  uint8_t dots[MAX_DOTS][4];  // R, G, B, motion
};

// The list of the gallery in flash.
struct StoredGallery {
  uint16_t interval_s;
  char items[400];
};

void NotameshComponent::setup() {
#ifdef USE_NOTAMESH_GALLERY
  this->gallery_pref_ = global_preferences->make_preference<StoredGallery>(fnv1_hash("notamesh_gallery"));
  auto show = std::make_unique<StoredGallery>();
  if (this->gallery_pref_.load(show.get())) {
    show->items[sizeof(show->items) - 1] = '\0';
    this->gallery_.play(show->items, show->interval_s, nullptr);
  }
#endif
  if (!this->strip_light_) return;
  this->picture_pref_ = global_preferences->make_preference<StoredPicture>(fnv1_hash("notamesh_picture"));
  auto stored = std::make_unique<StoredPicture>();
  if (!this->picture_pref_.load(stored.get())) return;
  std::vector<::notamesh::PictureDot> picture(std::min(stored->count, StoredPicture::MAX_DOTS));
  for (size_t i = 0; i < picture.size(); i++) {
    const uint8_t *d = stored->dots[i];
    picture[i] = {nmfl::CRGB(d[0], d[1], d[2]), static_cast<::notamesh::Motion>(d[3])};
  }
  this->strip_.set_picture(std::move(picture));
}

void NotameshComponent::set_picture(const std::string &text) {
  std::string rejected;
  const auto picture = ::notamesh::parse_picture(text, StoredPicture::MAX_DOTS, &rejected);
  if (!rejected.empty()) ESP_LOGW(TAG, "Picture: rejected %s", rejected.c_str());
  auto stored = std::make_unique<StoredPicture>();
  stored->count = picture.size();
  for (size_t i = 0; i < picture.size(); i++) {
    const auto &dot = picture[i];
    const uint8_t d[4] = {dot.color.r, dot.color.g, dot.color.b, static_cast<uint8_t>(dot.motion)};
    std::copy(d, d + 4, stored->dots[i]);
  }
  this->picture_pref_.save(stored.get());
  ESP_LOGI(TAG, "Picture: %u LEDs", stored->count);
  this->strip_.set_picture(picture);
}

#ifdef USE_NOTAMESH_GALLERY
bool NotameshComponent::play_gallery(const std::string &items, int interval_s) {
  std::string rejected;
  const uint16_t interval = clamp(interval_s, 0, 65535);
  const bool known = this->gallery_.play(items, interval, &rejected);
  if (!rejected.empty()) ESP_LOGW(TAG, "Gallery: there is no %s", rejected.c_str());
  if (!known) return false;
  ESP_LOGI(TAG, "Gallery: %s, %u s each", items.c_str(), interval);
  auto stored = std::make_unique<StoredGallery>();
  stored->interval_s = interval;
  // After a power loss a list that is too long starts with the pictures that fit
  const std::string fitting = ::notamesh::fit_items(items, sizeof(stored->items) - 1);
  std::copy(fitting.begin(), fitting.end(), stored->items);
  this->gallery_pref_.save(stored.get());
  return true;
}
#endif

void NotameshComponent::set_smooth(bool smooth) {
  this->fade_.set_enabled(smooth);
  this->star_.set_smooth(smooth);
}

void NotameshComponent::source_started(Source source) {
  // A change of the effect: ESPHome stops the old one and starts the new one at once. Otherwise the light was off or had a plain
  // color. Turning it on without an effect gives 50 ms of a plain color (strip-part.yaml), which must not fade.
  const bool switched = this->source_ != Source::NONE && millis() - this->source_stopped_ms_ <= 10;
  this->previous_source_ = switched ? this->source_ : Source::NONE;
  this->source_ = source;
  if (!switched) {
    this->fade_.cancel();
    return;
  }
  // The engine and the star have their own transition between their effects; the gallery starts it with the first frame
  const bool own = source == this->previous_source_ && (source == Source::ENGINE || source == Source::STAR);
  if (!own && source != Source::GALLERY) this->fade_.arm();
}

void NotameshComponent::source_stopped() { this->source_stopped_ms_ = millis(); }

void NotameshComponent::sync_clock() {
  // component.update of sntp does nothing on the ESP32, so ask the client itself.
  if (!esp_sntp_restart()) ESP_LOGW(TAG, "The time client is not running, there will be no sync");
}

void NotameshComponent::new_year_rehearse() {
  ESP_LOGI(TAG, "New Year: rehearsal, the countdown starts with the next minute");
  this->new_year_.rehearse(utc_ms());
  this->sync_clock();
}

bool NotameshComponent::new_year_time(int32_t *t) {
  const bool running = this->new_year_.active(utc_ms(), t);
  if (running != this->new_year_running_) {
    this->new_year_running_ = running;
    if (running)
      ESP_LOGI(TAG, "New Year: the show started, %d ms to midnight", static_cast<int>(-*t));
    else
      ESP_LOGI(TAG, "New Year: the show is over, back to the previous effect");
  }
  return running;
}

void NotameshComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "notamesh 4.3 (port):");
  const auto &e = this->engine_;
  if (!e.started()) {
    ESP_LOGCONFIG(TAG, "  engine not started yet (it starts with the first effect frame)");
    return;
  }
  ESP_LOGCONFIG(TAG, "  Pixels: %u of %u", e.num_leds(), e.max_leds());
  ESP_LOGCONFIG(TAG, "  Effect: %s%s", ::notamesh::mode_name(e.current_mode()), e.demo_active() ? " (demo)" : "");
  ESP_LOGCONFIG(TAG, "  Palette: %s", ::notamesh::palette_name(e.current_palette()));
}

}  // namespace notamesh_esp
}  // namespace esphome
