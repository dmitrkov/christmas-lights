// ESPHome light effects: "Demo" and the single effects 0..121 on top of the notamesh engine, "Night light" on top of
// NightLight, the star effects on top of Star, the strip effects on top of Strip, the curtain effects on top of Curtain and
// Gallery. The engine wrappers use one engine, so a switch from HA goes through the smooth transition, as in the demo.
#pragma once

#include <esp_heap_caps.h>

#include <algorithm>
#include <utility>
#include <vector>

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

// Shared by all the effects: the New Year show on top, the smooth transition, the output of a frame. A subclass draws in draw_().
class NotameshEffectBase : public light::AddressableLightEffect {
 public:
  explicit NotameshEffectBase(const char *name) : AddressableLightEffect(name) {}
  void set_parent(NotameshComponent *parent) { this->parent_ = parent; }

  void stop() override {
    this->parent_->source_stopped();
    AddressableLightEffect::stop();
  }

  void apply(light::AddressableLight &it, const Color &current_color) override {
    if (draw_new_year(this->parent_, it, this->state_, &this->new_year_frame_ms_)) {
      this->parent_->fade().cancel();
      return;
    }
    this->draw_(it, millis());
  }

 protected:
  virtual void draw_(light::AddressableLight &it, uint32_t now) = 0;

  // Sends a frame to the string. fresh: it is new; between new frames only the fade updates the string. raw: the levels are final,
  // past the brightness of the light. The fade mixes what is in the buffer, so the brightness and the current limit are in it.
  void show_(light::AddressableLight &it, const ::nmfl::CRGB *leds, int count, bool fresh, uint32_t now, bool raw = false) {
    auto &fade = this->parent_->fade();
    if (!fresh && !fade.due(now)) return;
    const int n = std::min<int>(it.size(), count);
    if (fresh && fade.armed()) {
      std::vector<::nmfl::CRGB> shown;
      shown.reserve(n);
      for (int i = 0; i < n; i++) {
        const Color c = it[i].get_raw();
        shown.emplace_back(c.r, c.g, c.b);
      }
      fade.begin(std::move(shown), now);
    }
    for (int i = 0; i < n; i++) {
      const Color c(leds[i].r, leds[i].g, leds[i].b);
      if (raw)
        it[i].set_raw(c);
      else
        it[i] = c;
    }
    if (fade.active()) {
      fade.advance(now);
      for (int i = 0; i < n; i++) {
        const Color target = it[i].get_raw();
        const auto c = fade.mix(i, ::nmfl::CRGB(target.r, target.g, target.b));
        it[i].set_raw(Color(c.r, c.g, c.b));
      }
    }
    it.schedule_show();
  }

  NotameshComponent *parent_{nullptr};
  uint32_t new_year_frame_ms_{0};
};

class NotameshEngineEffect : public NotameshEffectBase {
 public:
  explicit NotameshEngineEffect(const char *name) : NotameshEffectBase(name) {}
  void start() override { this->parent_->source_started(Source::ENGINE); }

 protected:
  void draw_(light::AddressableLight &it, uint32_t now) override {
    auto &engine = this->parent_->engine();
    if (!engine.started()) engine.begin(it.size(), static_cast<uint16_t>(random_uint32()), now);
    const bool fresh = engine.tick(now);
    this->show_(it, engine.leds(), engine.max_leds(), fresh, now);
  }
};

class NotameshModeEffect : public NotameshEngineEffect {
 public:
  explicit NotameshModeEffect(const char *name) : NotameshEngineEffect(name) {}
  void set_mode(uint8_t mode) { this->mode_ = mode; }
  void start() override {
    NotameshEngineEffect::start();
    this->parent_->engine().select_mode(this->mode_);
  }

 protected:
  uint8_t mode_{0};
};

class NotameshDemoEffect : public NotameshEngineEffect {
 public:
  explicit NotameshDemoEffect(const char *name) : NotameshEngineEffect(name) {}
  void start() override {
    NotameshEngineEffect::start();
    this->parent_->engine().start_demo();
  }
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
class NotameshNightEffect : public NotameshEffectBase {
 public:
  explicit NotameshNightEffect(const char *name) : NotameshEffectBase(name) {}

  void start() override {
    this->parent_->source_started(Source::NIGHT);
    this->parent_->set_engine_idle(true);
    this->restart_ = true;  // the real start is on the first frame: after a power-on restore, the settings come later
  }
  void stop() override {
    this->parent_->set_engine_idle(false);
#ifdef USE_NOTAMESH_GALLERY
    this->parent_->curtain_night().stop();
#endif
    NotameshEffectBase::stop();
  }

 protected:
  void draw_(light::AddressableLight &it, uint32_t now) override {
#ifdef USE_NOTAMESH_GALLERY  // the curtain has its own night light
    auto &night = this->parent_->curtain_night();
    if (this->restart_) {
      night.start(it.size(), now);
      if (!this->parent_->fade().armed()) {  // no fade: the old picture goes dark until the first one is drawn
        it.all() = Color::BLACK;
        it.schedule_show();
      }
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
    const bool fresh = night.tick(now);
    this->show_(it, night.leds(), night.max_leds(), fresh, now, true);
  }

#ifdef USE_NOTAMESH_GALLERY
  GalleryWorker worker_;
#endif
  bool restart_{false};
};

// Star effects: the light is a light.partition of 12 points in the logical order (see star_effects.h).
class NotameshStarEffect : public NotameshEffectBase {
 public:
  explicit NotameshStarEffect(const char *name) : NotameshEffectBase(name) {}
  void set_parent(NotameshComponent *parent) {
    this->parent_ = parent;
    parent->set_star_light();
  }
  void set_effect(uint8_t effect) { this->effect_ = static_cast<::notamesh::StarEffect>(effect); }

  void start() override {
    this->parent_->source_started(Source::STAR);
    this->parent_->star().select(this->effect_);
  }

 protected:
  void draw_(light::AddressableLight &it, uint32_t now) override {
    auto &star = this->parent_->star();
    if (!star.started()) star.begin(static_cast<uint16_t>(random_uint32()), now);
    const bool fresh = star.tick(now);
    this->show_(it, star.leds(), ::notamesh::kStarPixels, fresh, now);
  }

  ::notamesh::StarEffect effect_{::notamesh::StarEffect::kTwinkle};
};

// Original iDeal Led effects: shared by the strip and the curtain (see native.h). A subclass selects its effect in start().
class NotameshNativeEffect : public NotameshEffectBase {
 public:
  explicit NotameshNativeEffect(const char *name) : NotameshEffectBase(name) {}

  void start() override {
    this->parent_->source_started(Source::NATIVE);
    this->parent_->set_engine_idle(true);
    this->player().take_recolored();  // colors that changed while this effect was off need no fade
  }
  void stop() override {
    this->parent_->set_engine_idle(false);
    NotameshEffectBase::stop();
  }

 protected:
  virtual ::notamesh::NativePlayer &player() = 0;

  void draw_(light::AddressableLight &it, uint32_t now) override {
    auto &player = this->player();
    if (!player.started()) {
      player.begin(it.size(), static_cast<uint16_t>(random_uint32()), now);
      player.take_recolored();  // colors restored after a power-on
    }
    if (player.take_recolored()) this->parent_->fade().arm();  // an automation changes the colors before the effect
    const bool fresh = player.tick(now);
    this->show_(it, player.leds(), player.max_leds(), fresh, now);
  }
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
    NotameshNativeEffect::start();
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
  void set_effect(uint8_t effect) { this->effect_ = static_cast<::notamesh::CurtainEffect>(effect); }

  void start() override {
    NotameshNativeEffect::start();
    this->parent_->curtain().select(this->effect_);
  }

 protected:
  ::notamesh::NativePlayer &player() override { return this->parent_->curtain(); }

  ::notamesh::CurtainEffect effect_{::notamesh::CurtainEffect::kEffect01};
};

#ifdef USE_NOTAMESH_GALLERY
// Gallery of a curtain, Home Assistant gives the list (see gallery.h).
class NotameshGalleryEffect : public NotameshEffectBase {
 public:
  explicit NotameshGalleryEffect(const char *name) : NotameshEffectBase(name) {}

  void start() override {
    this->parent_->source_started(Source::GALLERY);
    this->parent_->set_engine_idle(true);
    this->parent_->gallery().restart(this->parent_->previous_source() == Source::NONE);
  }
  void stop() override {
    this->parent_->set_engine_idle(false);
    NotameshEffectBase::stop();
  }

 protected:
  void draw_(light::AddressableLight &it, uint32_t now) override {
    auto &gallery = this->parent_->gallery();
    if (!gallery.started()) gallery.begin(it.size(), now);
    this->worker_.work(gallery);
    const bool entering = gallery.entering();
    const bool fresh = gallery.tick(now);
    if (gallery.entering()) {
      this->draw_previous_(it, now);
      return;
    }
    // A new picture fades in, except for the first one after the light was turned on
    if (gallery.take_switched() && !(entering && this->parent_->previous_source() == Source::NONE)) this->parent_->fade().arm();
    this->show_(it, gallery.leds(), gallery.max_leds(), fresh, now);
  }

  // Until the first picture is drawn, the effect before the gallery moves on. The night light stands still: its memory is free.
  void draw_previous_(light::AddressableLight &it, uint32_t now) {
    if (this->parent_->previous_source() == Source::NATIVE) {
      auto &curtain = this->parent_->curtain();
      const bool fresh = curtain.tick(now);
      this->show_(it, curtain.leds(), curtain.max_leds(), fresh, now);
    } else if (this->parent_->previous_source() == Source::ENGINE) {
      auto &engine = this->parent_->engine();
      if (!engine.started()) return;
      const bool fresh = engine.tick(now);
      this->show_(it, engine.leds(), engine.max_leds(), fresh, now);
    }
  }

  GalleryWorker worker_;
};
#endif

}  // namespace notamesh_esp
}  // namespace esphome
