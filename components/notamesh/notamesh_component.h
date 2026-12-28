// ESPHome component: holds the notamesh engine used by the light effects and the HA entities (YAML lambdas).
#pragma once

#include "esphome/core/component.h"

#include "engine.h"
#include "night.h"
#include "star.h"

namespace esphome {
namespace notamesh_esp {

class NotameshComponent : public Component {
 public:
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  // The engine: settings setters, select_mode, start_demo (see engine.h).
  ::notamesh::Engine &engine() { return this->engine_; }

  // Night light: set_enabled, set_brightness_pct (see night.h).
  ::notamesh::NightLight &night() { return this->night_; }
  bool night_active() const { return this->night_active_; }
  void set_night_active(bool active) { this->night_active_ = active; }

  // Star: set_colors (see star.h).
  ::notamesh::Star &star() { return this->star_; }

 protected:
  ::notamesh::Engine engine_;
  ::notamesh::NightLight night_;
  ::notamesh::Star star_;
  bool night_active_{false};
};

}  // namespace notamesh_esp
}  // namespace esphome
