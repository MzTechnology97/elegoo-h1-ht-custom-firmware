#include "h1ht_updater.h"

#include <algorithm>
#include <cinttypes>
#include <cstdio>

#include "esphome/core/alloc_helpers.h"
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include "h1ht_protocol.h"

namespace esphome::h1ht_updater {

static const char *const TAG = "h1ht_updater";
static constexpr uint32_t BLOCK_BYTES = 192;
static constexpr size_t BYTES_PER_LOOP = 24;  // About 25 ms on the blocking ESP8266 software UART.
static constexpr uint32_t REPLY_TIMEOUT_MS = 2000;
static constexpr uint32_t RESTART_TIMEOUT_MS = 90000;
static constexpr uint8_t MAX_ATTEMPTS = 8;

static std::string version(uint32_t build) { return "R" + std::to_string(build); }

void H1HTUpdater::setup() {
  this->update_info_.title = "Elegoo H1 HT";
  this->update_info_.latest_version = version(this->build_);
  this->update_info_.summary = "Takes about 6 minutes. The dryer must be idle, below 50 °C, on its Home screen, "
                               "with remote control allowed on the touchscreen.";
  this->update_info_.release_url = "https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware";
}

void H1HTUpdater::dump_config() {
  ESP_LOGCONFIG(TAG, "H1 HT updater: bundled dryer build %" PRIu32 ", %" PRIu32 " bytes", this->build_, this->size_);
}

void H1HTUpdater::report_(const std::string &message) {
  ESP_LOGI(TAG, "%s", message.c_str());
  if (this->status_ != nullptr)
    this->status_->publish_state(message);
}

void H1HTUpdater::publish_idle_() {
  this->shown_build_ = this->dryer_build_;
  this->update_info_.current_version = version(this->dryer_build_);
  this->update_info_.has_progress = false;
  this->state_ = this->dryer_build_ < this->build_ ? update::UPDATE_STATE_AVAILABLE : update::UPDATE_STATE_NO_UPDATE;
  this->publish_state();
}

void H1HTUpdater::finish_(const char *message) {
  this->phase_ = Phase::IDLE;
  this->report_(message);
  this->publish_idle_();
}

void H1HTUpdater::send_(const std::string &line) {
  this->output_ = line;
  this->written_ = 0;
}

void H1HTUpdater::send_request_() {
  if (this->phase_ == Phase::TRANSFER) {
    uint8_t block[BLOCK_BYTES];
    const uint32_t length = std::min(BLOCK_BYTES, this->size_ - this->offset_);
    for (uint32_t i = 0; i < length; i++)
      block[i] = progmem_read_byte(this->data_ + this->offset_ + i);
    const std::string body = std::to_string(this->offset_) + "," + base64_encode(block, length);
    char suffix[8];
    snprintf(suffix, sizeof(suffix), "*%04X\n", static_cast<unsigned>(h1ht::crc(body)));
    this->send_("#" + body + suffix);
    return;
  }
  do {
    this->token_ = random_uint32();
  } while (this->token_ == 0);
  const bool begin = this->phase_ == Phase::BEGIN;
  this->send_(h1ht::frame(this->token_, begin ? "UPDATE" : "INSTALL", begin ? this->size_ : 0));
}

void H1HTUpdater::perform(bool force) {
  if (this->busy())
    return;
  if (this->dryer_build_ == 0) {
    this->report_("Dryer offline, or its firmware is older than R6: install R6 once from microSD");
    return;
  }
  if (!force && this->dryer_build_ >= this->build_)
    return;
  this->phase_ = Phase::BEGIN;
  this->attempts_ = this->percent_ = 0;
  this->offset_ = 0;
  this->update_info_.has_progress = true;
  this->update_info_.progress = 0;
  this->state_ = update::UPDATE_STATE_INSTALLING;
  this->publish_state();
  this->report_("Sending firmware to the dryer");
  this->send_request_();
}

void H1HTUpdater::cancel() {
  if (this->phase_ == Phase::IDLE || this->phase_ == Phase::RESTART)
    return;
  // The newline ends a partly written block. STOP ends the dryer's session; it is idle already.
  this->send_("\n" + h1ht::frame(random_uint32() | 1, "STOP", 0));
  this->finish_("Update cancelled; the dryer firmware was not changed");
}

void H1HTUpdater::loop() {
  if (this->written_ < this->output_.size()) {
    const size_t count = std::min(BYTES_PER_LOOP, this->output_.size() - this->written_);
    this->write_array(reinterpret_cast<const uint8_t *>(this->output_.data()) + this->written_, count);
    this->written_ += count;
    this->waiting_since_ = millis();
    return;
  }
  if (this->phase_ == Phase::IDLE)
    return;
  const uint32_t waited = millis() - this->waiting_since_;
  if (this->phase_ == Phase::RESTART) {
    if (waited > RESTART_TIMEOUT_MS)
      this->finish_("No telemetry after the restart: check the dryer, or restore it from microSD");
    return;
  }
  if (waited < REPLY_TIMEOUT_MS)
    return;
  if (++this->attempts_ > MAX_ATTEMPTS) {
    if (this->phase_ == Phase::INSTALL) {  // It may be installing: let the next telemetry decide.
      this->phase_ = Phase::RESTART;
      this->waiting_since_ = millis();
    } else {
      this->finish_("The dryer stopped answering; its firmware was not changed");
    }
    return;
  }
  this->send_request_();
}

void H1HTUpdater::on_reply(const std::string &line) {
  unsigned status, checksum;
  unsigned long next;
  char end;
  const auto star = line.rfind('*');
  if (star == std::string::npos ||
      sscanf(line.c_str(), "%%%u,%lu*%4x%c", &status, &next, &checksum, &end) != 3 ||
      h1ht::crc(line.substr(1, star - 1)) != checksum)
    return;
  if (this->phase_ == Phase::IDLE || this->phase_ == Phase::RESTART)
    return;
  if (status == 1) {
    this->phase_ = Phase::RESTART;
    this->waiting_since_ = millis();
    this->report_("Dryer is installing the firmware; the screen stays dark for about 15 seconds");
    return;
  }
  if (status != 0) {
    this->finish_("The dryer rejected the image; its firmware was not changed");
    return;
  }
  // A late reply to a repeated block arrives while the next line is still being written.
  if (this->written_ < this->output_.size() || next > this->size_)
    return;
  if (this->phase_ == Phase::TRANSFER && next <= this->offset_) {
    if (++this->attempts_ > MAX_ATTEMPTS) {
      this->finish_("The dryer does not store the image; its firmware was not changed");
      return;
    }
  } else {
    this->attempts_ = 0;
  }
  this->offset_ = next;
  this->phase_ = next == this->size_ ? Phase::INSTALL : Phase::TRANSFER;
  const auto percent = static_cast<uint8_t>(next * 100ULL / this->size_);
  if (percent != this->percent_) {
    this->percent_ = percent;
    this->update_info_.progress = percent;
    this->publish_state();
  }
  this->send_request_();
}

void H1HTUpdater::on_telemetry(uint32_t build, uint32_t ack_id, uint32_t ack_code) {
  this->dryer_build_ = build;
  switch (this->phase_) {
    case Phase::IDLE:
      if (build != 0 && build != this->shown_build_)
        this->publish_idle_();
      return;
    case Phase::BEGIN:
      if (ack_id != this->token_ || ack_code == 1)
        return;
      this->finish_(ack_code == 2   ? "Dryer busy: stop the cycle and return to its Home screen"
                    : ack_code == 4 ? "Dryer too hot or sensor fault: wait until the heater is below 50 °C"
                    : ack_code == 5 ? "Allow remote start on the dryer touchscreen first"
                                    : "The dryer refused the update");
      return;
    case Phase::TRANSFER:
      this->finish_("The dryer ended the transfer; its firmware was not changed");
      return;
    case Phase::INSTALL:  // The reply can get lost; the new build number still proves the installation.
      if (build != this->build_)
        return;
      break;
    case Phase::RESTART:
      break;
  }
  this->finish_(build == this->build_ ? "Dryer firmware updated" : "The dryer restarted with its previous firmware");
}

}  // namespace esphome::h1ht_updater
