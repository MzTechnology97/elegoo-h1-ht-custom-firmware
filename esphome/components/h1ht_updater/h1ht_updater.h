#pragma once

#include <string>

#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/uart/uart.h"
#include "esphome/components/update/update_entity.h"
#include "esphome/core/component.h"

namespace esphome::h1ht_updater {

// Stop-and-wait sender. The dryer names the next wanted offset in every reply, checks the complete image
// and installs it itself, so an interrupted transfer leaves the running dryer firmware unchanged.
// The UART receiver is shared: the YAML passes every received line to on_reply() or on_telemetry().
class H1HTUpdater : public update::UpdateEntity, public Component, public uart::UARTDevice {
 public:
  void set_firmware(const uint8_t *data, uint32_t size, uint32_t build) {
    this->data_ = data;
    this->size_ = size;
    this->build_ = build;
  }
  void set_status(text_sensor::TextSensor *status) { this->status_ = status; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  void perform(bool force) override;
  void check() override {}

  void on_reply(const std::string &line);
  void on_telemetry(uint32_t build, uint32_t ack_id, uint32_t ack_code);
  void on_offline() { this->dryer_build_ = 0; }
  void cancel();
  bool busy() const { return this->phase_ != Phase::IDLE; }

 protected:
  enum class Phase : uint8_t { IDLE, BEGIN, TRANSFER, INSTALL, RESTART };

  void send_(const std::string &line);
  void send_request_();
  void finish_(const char *message);
  void report_(const std::string &message);
  void publish_idle_();

  const uint8_t *data_{nullptr};
  uint32_t size_{0};
  uint32_t build_{0};
  text_sensor::TextSensor *status_{nullptr};

  Phase phase_{Phase::IDLE};
  uint32_t dryer_build_{0};
  uint32_t shown_build_{0};
  uint32_t offset_{0};
  uint32_t token_{0};
  uint32_t waiting_since_{0};
  uint8_t attempts_{0};
  uint8_t percent_{0};
  std::string output_;
  size_t written_{0};
};

}  // namespace esphome::h1ht_updater
