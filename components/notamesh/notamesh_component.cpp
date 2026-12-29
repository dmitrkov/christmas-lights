#include "notamesh_component.h"

#include <esp_sntp.h>
#include <sys/time.h>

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
