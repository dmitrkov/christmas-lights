#include "notamesh_component.h"

#include "esphome/core/log.h"

#include "names.h"
#include "palettes.h"

namespace esphome {
namespace notamesh_esp {

static const char *const TAG = "notamesh";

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
