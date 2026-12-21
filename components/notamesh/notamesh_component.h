// ESPHome component: holds the notamesh engine used by the light effects and the HA entities (YAML lambdas).
#pragma once

#include "esphome/core/component.h"

#include "engine.h"

namespace esphome {
namespace notamesh_esp {

class NotameshComponent : public Component {
 public:
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  // The engine: settings setters, select_mode, start_demo (see engine.h).
  ::notamesh::Engine &engine() { return this->engine_; }

 protected:
  ::notamesh::Engine engine_;
};

}  // namespace notamesh_esp
}  // namespace esphome
