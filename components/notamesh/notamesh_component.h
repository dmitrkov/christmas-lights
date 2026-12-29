// ESPHome component: holds the notamesh engine used by the light effects and the HA entities (YAML lambdas).
#pragma once

#include "esphome/core/component.h"

#include "engine.h"
#include "new_year.h"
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

  // New Year show: while it runs, the effects draw it instead of their own frame (see new_year.h).
  ::notamesh::NewYear &new_year() { return this->new_year_; }
  void sync_clock();  // ask for the time now, not at the next planned sync; without an answer the clock just goes on
  void new_year_rehearse();
  // ms from midnight by the system clock; false: the show is not running.
  bool new_year_time(int32_t *t);
  bool new_year_running() const { return this->new_year_running_; }  // as of the last call of new_year_time
  void set_star_light() { this->star_light_ = true; }  // the light of this board is a star, not a garland
  bool star_light() const { return this->star_light_; }

 protected:
  ::notamesh::Engine engine_;
  ::notamesh::NightLight night_;
  ::notamesh::Star star_;
  ::notamesh::NewYear new_year_;
  bool night_active_{false};
  bool star_light_{false};
  bool new_year_running_{false};
};

}  // namespace notamesh_esp
}  // namespace esphome
