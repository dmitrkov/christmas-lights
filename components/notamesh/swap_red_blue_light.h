// A strip made of two different ones: red and blue change places on the part from-to. ESPHome sets the channel order
// (channel_colors) only for the whole strip, so this light stands between it and the partition. The other pixels pass as they are.
// The pixels, the effect data and the current limit belong to the source strip, there is no buffer here.
#pragma once

#include <utility>

#include "esphome/core/defines.h"

#ifdef USE_LIGHT_PARTITION

#include "esphome/components/light/addressable_light.h"

namespace esphome {
namespace notamesh_esp {

class SwapRedBlueLight : public light::AddressableLight {
 public:
  SwapRedBlueLight(light::LightState *source, int32_t from, int32_t to)
      : source_(static_cast<light::AddressableLight *>(source->get_output())), from_(from), to_(to), swapper_(this) {
    this->accessor_ = &this->swapper_;
  }

  int32_t size() const override { return this->source_->size(); }
  void clear_effect_data() override { this->source_->clear_effect_data(); }
  light::LightTraits get_traits() override { return this->source_->get_traits(); }
  // The state of this light itself (always off) does not touch the pixels: only the partition writes them.
  void update_state(light::LightState *state) override {}
  void write_state(light::LightState *state) override {
    this->source_->schedule_show();
    this->mark_shown_();
  }

 protected:
  class Accessor final : public light::ESPColorAccessor {
   public:
    explicit Accessor(const SwapRedBlueLight *parent) : parent_(parent) {}

    Color get(int32_t index) const override { return this->swap_(index, this->view_(index).get()); }
    Color get_raw(int32_t index) const override { return this->swap_(index, this->view_(index).get_raw()); }
    uint8_t get_channel(int32_t index, uint8_t channel) const override {
      return this->view_(index).get_channel(this->channel_(index, channel));
    }
    uint8_t get_channel_raw(int32_t index, uint8_t channel) const override {
      return this->view_(index).get_channel_raw(this->channel_(index, channel));
    }
    uint8_t get_effect_data(int32_t index) const override { return this->view_(index).get_effect_data(); }

    void set(int32_t index, Color color) override { this->view_(index).set(this->swap_(index, color)); }
    void set_raw(int32_t index, Color color) override { this->view_(index).set_raw(this->swap_(index, color)); }
    void set_channel(int32_t index, uint8_t channel, uint8_t value) override {
      this->view_(index).set_channel(this->channel_(index, channel), value);
    }
    void set_channel_raw(int32_t index, uint8_t channel, uint8_t value) override {
      this->view_(index).set_channel_raw(this->channel_(index, channel), value);
    }
    void set_effect_data(int32_t index, uint8_t value) override { this->view_(index).set_effect_data(value); }

    bool has_white_internal(int32_t index) const override { return this->view_(index).has_white_internal(); }  // NOLINT
#ifdef USE_LIGHT_POWER_ESTIMATION
    // The strip has the current limit: the partition takes its brightness scale from here.
    const light::ESPColorCorrection *get_color_correction_internal(int32_t index) const override {  // NOLINT
      return this->view_(index).get_color_correction_internal();  // NOLINT
    }
#endif

   private:
    light::ESPColorView view_(int32_t index) const { return (*this->parent_->source_)[index]; }
    bool swapped_(int32_t index) const { return index >= this->parent_->from_ && index <= this->parent_->to_; }
    Color swap_(int32_t index, Color color) const {
      if (this->swapped_(index)) std::swap(color.red, color.blue);
      return color;
    }
    uint8_t channel_(int32_t index, uint8_t channel) const {
      if (!this->swapped_(index)) return channel;
      if (channel == COLOR_CHANNEL_R) return COLOR_CHANNEL_B;
      if (channel == COLOR_CHANNEL_B) return COLOR_CHANNEL_R;
      return channel;
    }

    const SwapRedBlueLight *parent_;
  };

  light::AddressableLight *source_;
  int32_t from_;
  int32_t to_;
  Accessor swapper_;
};

}  // namespace notamesh_esp
}  // namespace esphome

#endif  // USE_LIGHT_PARTITION
