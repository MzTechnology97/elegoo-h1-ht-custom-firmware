#pragma once

#include "esphome/core/defines.h"
#ifdef USE_CLIMATE
#include <cmath>

#include "esphome/components/climate/climate.h"

namespace esphome::h1ht_updater {

// Shows the thermostat inside the dryer; it never regulates heat itself. The YAML sends commands from
// on_control, and the state changes only when telemetry shows what the dryer accepted.
class H1HTClimate : public climate::Climate {
 public:
  void on_telemetry(float temperature, float humidity, float target, uint32_t phase, bool heating) {
    // Warm start, drying, paused and awaiting recovery are an open cycle; idle and finished are not.
    const bool open = phase >= 1 && phase <= 4;
    const auto mode = open ? climate::CLIMATE_MODE_HEAT : climate::CLIMATE_MODE_OFF;
    const auto action = heating ? climate::CLIMATE_ACTION_HEATING
                        : open  ? climate::CLIMATE_ACTION_IDLE
                                : climate::CLIMATE_ACTION_OFF;
    if (this->known_ && same_(temperature, this->current_temperature) && same_(humidity, this->current_humidity) &&
        target == this->target_temperature && mode == this->mode && action == this->action)
      return;
    this->known_ = true;
    this->current_temperature = temperature;
    this->current_humidity = humidity;
    this->target_temperature = target;
    this->mode = mode;
    this->action = action;
    this->publish_state();
  }
  void on_offline() {
    this->current_temperature = this->current_humidity = NAN;
    this->publish_state();
  }

 protected:
  static bool same_(float a, float b) { return a == b || (std::isnan(a) && std::isnan(b)); }
  // Put the card back to the real state until the dryer confirms the command.
  void control(const climate::ClimateCall &call) override { this->publish_state(); }
  climate::ClimateTraits traits() override {
    climate::ClimateTraits traits;
    traits.add_feature_flags(climate::CLIMATE_SUPPORTS_CURRENT_TEMPERATURE |
                             climate::CLIMATE_SUPPORTS_CURRENT_HUMIDITY | climate::CLIMATE_SUPPORTS_ACTION);
    traits.set_supported_modes({climate::CLIMATE_MODE_OFF, climate::CLIMATE_MODE_HEAT});
    traits.set_visual_min_temperature(45);
    traits.set_visual_max_temperature(100);
    traits.set_visual_target_temperature_step(5);
    traits.set_visual_current_temperature_step(0.1f);
    return traits;
  }
  bool known_{false};
};

}  // namespace esphome::h1ht_updater
#endif
