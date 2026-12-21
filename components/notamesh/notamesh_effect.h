// ESPHome light effects on top of the notamesh engine: "Demo" and the single effects 0..121.
// All wrappers use one engine, so a switch from HA goes through the smooth transition, as in the demo.
#pragma once

#include <algorithm>

#include "esphome/components/light/addressable_light_effect.h"
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"

#include "notamesh_component.h"

namespace esphome {
namespace notamesh_esp {

class NotameshEffectBase : public light::AddressableLightEffect {
 public:
  explicit NotameshEffectBase(const char *name) : AddressableLightEffect(name) {}
  void set_parent(NotameshComponent *parent) { this->parent_ = parent; }

  void apply(light::AddressableLight &it, const Color &current_color) override {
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

}  // namespace notamesh_esp
}  // namespace esphome
