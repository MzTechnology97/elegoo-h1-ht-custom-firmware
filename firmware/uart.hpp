#pragma once

#include "cold_outputs.hpp"
#include "remote_command.hpp"

namespace h1::cold::uart {

inline constexpr unsigned historyCapacity = 8;
inline constexpr unsigned messageCapacity = 96;

struct Sample {
    int chamberHundredths;
    int heaterHundredths;
    int humidityTenths;
    bool chamberValid;
    bool heaterValid;
    bool lidOpen;
    hardware::Telemetry outputs;
    unsigned targetC;
    unsigned effectiveSeconds;
    Phase phase;
    unsigned remainingSeconds, durationSeconds, humidityTarget, humidityHoldMinutes, profile, rotation, notice;
    bool remoteStartAllowed, remoteArmed;
    unsigned manualFan, rotationSpeed, rotationRuns;
    bool displayEconomy, backlight, precision;
    unsigned mode, storageHumidity;
    bool ventInterval;
};

void preparePins();
void initialize();
void update(std::uint32_t now, const Sample& sample);
bool takeCommand(remote::Command& command);
void acknowledge(const remote::Command& command, remote::Result result);
unsigned messageCount();
const char* message(unsigned index);
bool takeMessagesChanged();
const remote::Network* network(std::uint32_t now); // Null when the ESP has been silent.
bool idle(); // No reply is queued or on the wire.

}  // namespace h1::cold::uart
