#pragma once

#include <cstdint>

// Receives an update over UART into the unused upper flash. The running application stays intact;
// boot.cpp installs the image after a restart.
namespace h1::cold::updater {

enum class Status : unsigned { receiving, installing, rejected };

bool begin(std::uint32_t bytes, std::uint32_t now);
void receive(const char* line, std::uint32_t now);
bool commit();
void cancel();
bool expired(std::uint32_t now);
bool active();
bool installing();
bool takeReply(Status& status, std::uint32_t& nextOffset);
bool replyPending();

}  // namespace h1::cold::updater
