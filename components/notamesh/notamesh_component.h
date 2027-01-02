// ESPHome component: holds the notamesh engine used by the light effects and the HA entities (YAML lambdas).
#pragma once

#include <string>

#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/core/preferences.h"

#include "curtain.h"
#include "curtain_night.h"
#include "engine.h"
#include "fade.h"
#include "gallery.h"
#include "new_year.h"
#include "night.h"
#include "star.h"
#include "strip.h"

namespace esphome {
namespace notamesh_esp {

// Who draws the light effect.
enum class Source : uint8_t { NONE, ENGINE, NIGHT, STAR, NATIVE, GALLERY };

class NotameshComponent : public Component {
 public:
  void setup() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  // The engine: settings setters, select_mode, start_demo (see engine.h).
  ::notamesh::Engine &engine() { return this->engine_; }

  // Night light: set_enabled, set_brightness_pct (see night.h).
  ::notamesh::NightLight &night() { return this->night_; }

  // The night light or an effect of a strip or a curtain is on, not the engine: the sensors of the current effect and palette
  // belong to them.
  bool engine_idle() const { return this->engine_idle_; }
  void set_engine_idle(bool idle) { this->engine_idle_ = idle; }

  // Star: set_colors (see star.h).
  ::notamesh::Star &star() { return this->star_; }

  // iDeal Led strip: set_colors, set_speed, set_reverse (see strip.h).
  ::notamesh::Strip &strip() { return this->strip_; }
  void set_strip_light() { this->strip_light_ = true; }  // the light of this board is a strip: load the picture from flash
  void set_picture(const std::string &text);             // picture of single LEDs from HA; it survives a power loss

  // iDeal Led curtain: set_colors, set_speed (see curtain.h).
  ::notamesh::Curtain &curtain() { return this->curtain_; }

#ifdef USE_NOTAMESH_GALLERY  // only the boards with the effect "Gallery" have it in the firmware
  // Gallery of the curtain: set_speed (see gallery.h).
  ::notamesh::Gallery &gallery() { return this->gallery_; }
  // A list of pictures separated by commas and the seconds for each, from HA; it survives a power loss. false: none is known,
  // the show did not change.
  bool play_gallery(const std::string &items, int interval_s);
  // Night light of the curtain instead of the garland one (see curtain_night.h).
  ::notamesh::CurtainNight &curtain_night() { return this->curtain_night_; }
#endif

  // Smooth transitions of the curtain, the strip and the star (see fade.h); off by default, YAML turns them on. A garland does not
  // need them: the engine has its own.
  void set_smooth(bool smooth);
  ::notamesh::Fade &fade() { return this->fade_; }
  // The light effects call these from start() and stop().
  void source_started(Source source);
  void source_stopped();
  Source previous_source() const { return this->previous_source_; }  // what was on before; NONE: the light was just turned on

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
  ::notamesh::Strip strip_;
  ::notamesh::Curtain curtain_;
#ifdef USE_NOTAMESH_GALLERY
  ::notamesh::Gallery gallery_;
  ::notamesh::CurtainNight curtain_night_;
  ESPPreferenceObject gallery_pref_;
#endif
  ::notamesh::NewYear new_year_;
  ::notamesh::Fade fade_;
  Source source_{Source::NONE};
  Source previous_source_{Source::NONE};
  uint32_t source_stopped_ms_{0};
  ESPPreferenceObject picture_pref_;
  bool strip_light_{false};
  bool engine_idle_{false};
  bool star_light_{false};
  bool new_year_running_{false};
};

}  // namespace notamesh_esp
}  // namespace esphome
