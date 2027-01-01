// ESPHome light effects: "Demo" and the single effects 0..121 on top of the notamesh engine, "Night light" on top of
// NightLight, the star effects on top of Star, the strip effects on top of Strip, the curtain effects on top of Curtain and
// Gallery. The engine wrappers use one engine, so a switch from HA goes through the smooth transition, as in the demo.
#pragma once

#include <esp_heap_caps.h>

#include <algorithm>

#include "esphome/components/light/addressable_light_effect.h"
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

#include "notamesh_component.h"

namespace esphome {
namespace notamesh_esp {

// Brightness of the light for the frames, past the slider in HA: current_values is neither published nor saved, the chosen
// value stays in remote_values.
inline void set_frame_brightness(light::AddressableLight &it, light::LightState *state, float brightness) {
  if (state->current_values.get_brightness() == brightness) return;
  state->current_values.set_brightness(brightness);
  it.update_state(state);
}

// New Year show: true means that it is running and has drawn the frame, so the effect skips its own. The show runs at full
// brightness, the current limit still works. The frame goes through Color, not set_raw: the limit is counted from levels that
// the previous frame has already dimmed, and a raw full frame would be dimmed more and more.
inline bool draw_new_year(NotameshComponent *parent, light::AddressableLight &it, light::LightState *state,
                          uint32_t *last_frame_ms) {
  int32_t t;
  const bool was_running = parent->new_year_running();
  if (!parent->new_year_time(&t)) {
    if (was_running) set_frame_brightness(it, state, state->remote_values.get_brightness());
    return false;
  }
  set_frame_brightness(it, state, 1.0f);  // on every frame: a command from HA during the show restores the chosen one
  const uint32_t now = millis();
  if (now - *last_frame_ms < ::notamesh::kNewYearFrameMs) return true;
  *last_frame_ms = now;
  const uint16_t num_leds = parent->engine().num_leds();
#ifdef USE_NOTAMESH_GALLERY  // the board of a curtain
  ::nmfl::CRGB grid[::notamesh::kCurtainLeds];
  ::notamesh::new_year_curtain(t, grid);
  for (int i = 0; i < it.size(); i++)
    it[i] = i < num_leds && i < ::notamesh::kCurtainLeds ? Color(grid[i].r, grid[i].g, grid[i].b) : Color::BLACK;
#else
  for (int i = 0; i < it.size(); i++) {
    const auto c = parent->star_light() ? ::notamesh::new_year_star(t, i) : ::notamesh::new_year_garland(t, i, num_leds);
    it[i] = Color(c.r, c.g, c.b);
  }
#endif
  it.schedule_show();
  return true;
}

class NotameshEffectBase : public light::AddressableLightEffect {
 public:
  explicit NotameshEffectBase(const char *name) : AddressableLightEffect(name) {}
  void set_parent(NotameshComponent *parent) { this->parent_ = parent; }

  void apply(light::AddressableLight &it, const Color &current_color) override {
    if (draw_new_year(this->parent_, it, this->state_, &this->new_year_frame_ms_)) return;
    auto &engine = this->parent_->engine();
    const uint32_t now = millis();
    if (!engine.started()) engine.begin(it.size(), static_cast<uint16_t>(random_uint32()), now);
    if (!engine.tick(now)) return;
    const auto *leds = engine.leds();
    const int n = std::min<int>(it.size(), engine.max_leds());
    for (int i = 0; i < n; i++) it[i] = Color(leds[i].r, leds[i].g, leds[i].b);
    it.schedule_show();
  }

 protected:
  NotameshComponent *parent_{nullptr};
  uint32_t new_year_frame_ms_{0};
};

class NotameshModeEffect : public NotameshEffectBase {
 public:
  explicit NotameshModeEffect(const char *name) : NotameshEffectBase(name) {}
  void set_mode(uint8_t mode) { this->mode_ = mode; }
  void start() override { this->parent_->engine().select_mode(this->mode_); }

 protected:
  uint8_t mode_{0};
};

class NotameshDemoEffect : public NotameshEffectBase {
 public:
  explicit NotameshDemoEffect(const char *name) : NotameshEffectBase(name) {}
  void start() override { this->parent_->engine().start_demo(); }
};

#ifdef USE_NOTAMESH_GALLERY
// The board draws the pictures of the curtain little by little, at most GALLERY_WORK_US per loop: the rest is for Wi-Fi and the
// API. When a picture is ready, the log tells how long it took: float on the C3 is in software.
class GalleryWorker {
 public:
  template<typename T> void work(T &source) {
    if (!source.busy()) return;
    const uint32_t from = micros();
    for (uint32_t at = from, next; source.busy() && at - from < GALLERY_WORK_US; at = next) {
      source.work();
      next = micros();
      this->longest_us_ = std::max(this->longest_us_, next - at);
    }
    this->total_us_ += micros() - from;
    if (source.busy()) return;
    ESP_LOGD("notamesh", "Picture ready: loop %u ms, longest string %u us; heap: %u KB free, largest block %u KB",
             static_cast<unsigned>(this->total_us_ / 1000), static_cast<unsigned>(this->longest_us_),
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_8BIT) / 1024),
             static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) / 1024));
    this->total_us_ = this->longest_us_ = 0;
  }

 protected:
  static constexpr uint32_t GALLERY_WORK_US = 8000;
  uint32_t total_us_{0};
  uint32_t longest_us_{0};
};
#endif

// "Night light" does not use the notamesh engine. Its levels are final (night light brightness, rounded once), so they
// go to the strip with set_raw, past the brightness of the light: a second 8-bit rounding would spoil the smoothness
// at 1..5 %.
class NotameshNightEffect : public light::AddressableLightEffect {
 public:
  explicit NotameshNightEffect(const char *name) : AddressableLightEffect(name) {}
  void set_parent(NotameshComponent *parent) { this->parent_ = parent; }

  void start() override {
    this->parent_->set_engine_idle(true);
    this->restart_ = true;  // the real start is on the first frame: after a power-on restore, the settings come later
  }
  void stop() override {
    this->parent_->set_engine_idle(false);
#ifdef USE_NOTAMESH_GALLERY
    this->parent_->curtain_night().stop();
#endif
    AddressableLightEffect::stop();
  }

  void apply(light::AddressableLight &it, const Color &current_color) override {
    if (draw_new_year(this->parent_, it, this->state_, &this->new_year_frame_ms_)) return;
    const uint32_t now = millis();
#ifdef USE_NOTAMESH_GALLERY  // the curtain has its own night light
    auto &night = this->parent_->curtain_night();
    if (this->restart_) {
      night.start(it.size(), now);
      it.all() = Color::BLACK;  // the old picture is off while the first one is drawn
      it.schedule_show();
      this->restart_ = false;
    }
    this->worker_.work(night);
#else
    auto &night = this->parent_->night();
    if (this->restart_) {
      night.start(it.size(), static_cast<uint16_t>(random_uint32()), now);
      this->restart_ = false;
    }
#endif
    if (!night.tick(now)) return;
    const auto *leds = night.leds();
    const int n = std::min<int>(it.size(), night.max_leds());
    for (int i = 0; i < n; i++) it[i].set_raw(Color(leds[i].r, leds[i].g, leds[i].b));
    it.schedule_show();
  }

 protected:
  NotameshComponent *parent_{nullptr};
#ifdef USE_NOTAMESH_GALLERY
  GalleryWorker worker_;
#endif
  bool restart_{false};
  uint32_t new_year_frame_ms_{0};
};

// Star effects: the light is a light.partition of 12 points in the logical order (see star_effects.h).
class NotameshStarEffect : public light::AddressableLightEffect {
 public:
  explicit NotameshStarEffect(const char *name) : AddressableLightEffect(name) {}
  void set_parent(NotameshComponent *parent) {
    this->parent_ = parent;
    parent->set_star_light();
  }
  void set_effect(uint8_t effect) { this->effect_ = static_cast<::notamesh::StarEffect>(effect); }

  void start() override { this->parent_->star().select(this->effect_); }

  void apply(light::AddressableLight &it, const Color &current_color) override {
    if (draw_new_year(this->parent_, it, this->state_, &this->new_year_frame_ms_)) return;
    auto &star = this->parent_->star();
    const uint32_t now = millis();
    if (!star.started()) star.begin(static_cast<uint16_t>(random_uint32()), now);
    if (!star.tick(now)) return;
    const auto *leds = star.leds();
    const int n = std::min<int>(it.size(), ::notamesh::kStarPixels);
    for (int i = 0; i < n; i++) it[i] = Color(leds[i].r, leds[i].g, leds[i].b);
    it.schedule_show();
  }

 protected:
  NotameshComponent *parent_{nullptr};
  ::notamesh::StarEffect effect_{::notamesh::StarEffect::kTwinkle};
  uint32_t new_year_frame_ms_{0};
};

// Original iDeal Led effects: shared by the strip and the curtain (see native.h). A subclass selects its effect in start().
class NotameshNativeEffect : public light::AddressableLightEffect {
 public:
  explicit NotameshNativeEffect(const char *name) : AddressableLightEffect(name) {}

  void stop() override {
    this->parent_->set_engine_idle(false);
    AddressableLightEffect::stop();
  }

  void apply(light::AddressableLight &it, const Color &current_color) override {
    if (draw_new_year(this->parent_, it, this->state_, &this->new_year_frame_ms_)) return;
    auto &player = this->player();
    const uint32_t now = millis();
    if (!player.started()) player.begin(it.size(), static_cast<uint16_t>(random_uint32()), now);
    if (!player.tick(now)) return;
    const auto *leds = player.leds();
    const int n = std::min<int>(it.size(), player.max_leds());
    for (int i = 0; i < n; i++) it[i] = Color(leds[i].r, leds[i].g, leds[i].b);
    it.schedule_show();
  }

 protected:
  virtual ::notamesh::NativePlayer &player() = 0;

  NotameshComponent *parent_{nullptr};
  uint32_t new_year_frame_ms_{0};
};

// Original effects and pictures of an iDeal Led strip (see strip.h).
class NotameshStripEffect : public NotameshNativeEffect {
 public:
  explicit NotameshStripEffect(const char *name) : NotameshNativeEffect(name) {}
  void set_parent(NotameshComponent *parent) {
    this->parent_ = parent;
    parent->set_strip_light();
  }
  void set_effect(uint8_t effect) { this->effect_ = static_cast<::notamesh::StripEffect>(effect); }

  void start() override {
    this->parent_->set_engine_idle(true);
    this->parent_->strip().select(this->effect_);
  }

 protected:
  ::notamesh::NativePlayer &player() override { return this->parent_->strip(); }

  ::notamesh::StripEffect effect_{::notamesh::StripEffect::kEffect01};
};

// Simple effects of the original controller of a curtain (see curtain.h).
class NotameshCurtainEffect : public NotameshNativeEffect {
 public:
  explicit NotameshCurtainEffect(const char *name) : NotameshNativeEffect(name) {}
  void set_parent(NotameshComponent *parent) { this->parent_ = parent; }
  void set_effect(uint8_t effect) { this->effect_ = static_cast<::notamesh::CurtainEffect>(effect); }

  void start() override {
    this->parent_->set_engine_idle(true);
    this->parent_->curtain().select(this->effect_);
  }

 protected:
  ::notamesh::NativePlayer &player() override { return this->parent_->curtain(); }

  ::notamesh::CurtainEffect effect_{::notamesh::CurtainEffect::kEffect01};
};

#ifdef USE_NOTAMESH_GALLERY
// Gallery of a curtain, Home Assistant gives the list (see gallery.h).
class NotameshGalleryEffect : public light::AddressableLightEffect {
 public:
  explicit NotameshGalleryEffect(const char *name) : AddressableLightEffect(name) {}
  void set_parent(NotameshComponent *parent) { this->parent_ = parent; }

  void start() override {
    this->parent_->set_engine_idle(true);
    if (this->parent_->gallery().started()) this->parent_->gallery().restart();
  }
  void stop() override {
    this->parent_->set_engine_idle(false);
    AddressableLightEffect::stop();
  }

  void apply(light::AddressableLight &it, const Color &current_color) override {
    if (draw_new_year(this->parent_, it, this->state_, &this->new_year_frame_ms_)) return;
    auto &gallery = this->parent_->gallery();
    const uint32_t now = millis();
    if (!gallery.started()) gallery.begin(it.size(), now);
    this->worker_.work(gallery);
    if (!gallery.tick(now)) return;
    const auto *leds = gallery.leds();
    const int n = std::min<int>(it.size(), gallery.max_leds());
    for (int i = 0; i < n; i++) it[i] = Color(leds[i].r, leds[i].g, leds[i].b);
    it.schedule_show();
  }

 protected:
  NotameshComponent *parent_{nullptr};
  GalleryWorker worker_;
  uint32_t new_year_frame_ms_{0};
};
#endif

}  // namespace notamesh_esp
}  // namespace esphome
