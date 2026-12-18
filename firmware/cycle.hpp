#pragma once

#include "heat_control.hpp"
#include "vent_control.hpp"

#include <array>

namespace h1::cold {

struct Preset {
    const char* name;
    int celsius;
    unsigned humidity; // Since R14: drying may end early at this %RH, see presetHumidityHoldMinutes.
    unsigned maintenance; // Keeps dry filament dry while it prints.
    unsigned storage; // Smart storage by material: %RH that starts a run.
    unsigned storageMinutes; // Smart storage by material: time at the maintenance temperature.
};

inline constexpr Preset presets[]{
    {"PLA", 55, 15, 45, 40, 120}, {"PETG", 65, 15, 50, 35, 120}, {"TPU", 70, 10, 50, 30, 180}, {"ABS", 70, 10, 60, 40, 120},
    {"ASA", 80, 10, 60, 40, 120}, {"PET", 80, 10, 60, 35, 120}, {"PP", 80, 10, 55, 45, 120}, {"PC", 80, 5, 65, 25, 180},
    {"PA", 80, 5, 65, 20, 240}, {"PAHT-CF", 80, 5, 65, 20, 240}, {"PVA (80°C)", 80, 5, 45, 15, 240}, {"PVA (45°C)", 45, 10, 45, 15, 240},
};
inline constexpr unsigned presetCount = sizeof presets / sizeof presets[0];
inline constexpr unsigned presetSeconds = 8 * 60 * 60;
// Warm air reads low humidity whatever the spool holds, so a preset dries at least this long below its level.
inline constexpr unsigned presetHumidityHoldMinutes = presetSeconds / 60 / 2;
inline constexpr unsigned customProfile = presetCount;
inline constexpr unsigned customTemperatureMin = 45;
inline constexpr unsigned customTemperatureStep = 5;
inline constexpr unsigned customTemperatureDefault = 55;
inline constexpr unsigned customTimeStepMinutes = 30;
inline constexpr unsigned customTimeMaxMinutes = 96 * 60;
inline constexpr unsigned customTimeDefaultMinutes = presetSeconds / 60;

inline constexpr unsigned regularTemperatureLimit = 85;
inline constexpr unsigned maintenanceMax = 65; // Custom and saved programs: 15 °C below drying, 45-65 °C.
inline constexpr unsigned storageHumidityMax = 60;
inline constexpr unsigned storageHumidityStep = 5;
inline constexpr unsigned storageByMaterial = 1; // Since R13: each material's own level and time.
inline constexpr unsigned storageRunMinutes = 120; // A fixed level, Custom and saved profiles.
inline constexpr unsigned minDryingFan = 50; // Less airflow than this is not allowed over a hot heater.
inline constexpr unsigned savedProfileCount = 8;
inline constexpr unsigned profileNameLength = 16;
inline constexpr unsigned firstSavedProfile = customProfile + 1;
// Added in R12. Their indices follow the saved profiles, so the older indices keep their meaning in flash and over UART.
inline constexpr Preset extraPresets[]{
    {"PLA-CF", 55, 15, 45, 35, 120}, {"PETG-CF", 65, 15, 50, 30, 120}, {"PCTG", 65, 15, 50, 35, 120}, {"PVB", 50, 10, 45, 30, 180},
    {"HIPS", 70, 10, 55, 40, 120}, {"PBT", 80, 10, 60, 30, 120}, {"ABS-GF", 80, 10, 60, 35, 120}, {"ASA-CF", 80, 10, 60, 35, 120},
    {"PC-ABS", 80, 5, 60, 30, 180}, {"PET-CF", 80, 10, 60, 30, 120}, {"PA6-CF", 80, 5, 65, 20, 240}, {"PA12-CF", 80, 5, 65, 25, 180},
    {"PPA-CF", 80, 5, 65, 15, 240},
};
inline constexpr unsigned extraPresetCount = sizeof extraPresets / sizeof extraPresets[0];
inline constexpr unsigned firstExtraProfile = firstSavedProfile + savedProfileCount;
inline constexpr unsigned profileCount = firstExtraProfile + extraPresetCount;
constexpr bool savedProfile(unsigned profile) { return profile >= firstSavedProfile && profile < firstExtraProfile; }
// The built-in preset of a profile index; nullptr for Custom and saved profiles.
constexpr const Preset* builtInPreset(unsigned profile) {
    if (profile < presetCount) return &presets[profile];
    if (profile >= firstExtraProfile && profile < profileCount) return &extraPresets[profile - firstExtraProfile];
    return nullptr;
}
inline constexpr unsigned powerOnOff = 0xff;
inline constexpr unsigned powerOnLast = 0xfe;
inline constexpr unsigned powerOnCountdownSeconds = 10;
inline constexpr unsigned maxTimedSeconds = UINT32_MAX / 1000 - 1;
inline constexpr std::array<unsigned, 5> sleepMinutes{0, 1, 5, 15, 30};
inline constexpr unsigned soundBoot = 1, soundStart = 2, soundStop = 4, soundError = 8;
inline constexpr unsigned allSounds = soundBoot | soundStart | soundStop | soundError;

struct Filament {
    char name[profileNameLength + 1]{};
    unsigned temperature = customTemperatureDefault;
    unsigned minutes = customTimeDefaultMinutes;
    unsigned humidity = 0;
    unsigned humidityHoldMinutes = 0;

    bool exists() const { return name[0] != 0; }
    bool valid() const;
};

struct DryingProgram {
    unsigned temperature = 0;
    unsigned minutes = 0;
    unsigned humidity = 0;
    unsigned humidityHoldMinutes = 0;
    unsigned profile = powerOnOff;

    bool matches(const DryingProgram& other) const {
        return temperature == other.temperature && minutes == other.minutes &&
               humidity == other.humidity && humidityHoldMinutes == other.humidityHoldMinutes;
    }
};

enum class Rotation { off, interval, continuous };
inline constexpr unsigned minRotationSpeed = 50;
inline constexpr unsigned maxRotationSpeed = 100;
inline constexpr unsigned extendedRotationSpeed = 200;
inline constexpr unsigned rotationSpeedStep = 25;
inline constexpr unsigned defaultRotationRuns = 2;
inline constexpr unsigned maxRotationRuns = 5;

struct Settings {
    unsigned profile = 0;
    bool fahrenheit = false;
    Rotation rotation = Rotation::off;
    bool lidDetection = true;
    unsigned soundMask = allSounds;
    unsigned customTemperature = customTemperatureDefault;
    unsigned customMinutes = customTimeDefaultMinutes;

    unsigned customHumidity = 0;
    unsigned customHumidityHoldMinutes = 0;
    unsigned volume = 100;
    unsigned displayTimeout = 0;
    bool highTemperature = false;
    std::array<Filament, savedProfileCount> filaments{};
    bool uartEnabled = false;
    bool filamentReminder = true;
    unsigned powerOnProfile = powerOnOff;
    DryingProgram lastProgram{};
    unsigned rotationSpeed = maxRotationSpeed;
    unsigned rotationRuns = defaultRotationRuns;
    bool precisionHeat = false;
    bool fastRotation = false;
    bool remoteArmed = true; // Only matters once UART is turned on at the display.
    bool displayEconomy = false;
    Rotation preferredRotation = Rotation::interval;
    unsigned holdCelsius = 0; // Not saved: replaces the drying target during maintenance and storage runs.
    unsigned storageHumidity = 0; // %RH that starts a storage run; 0 is off, storageByMaterial uses the material's.
    bool ventInterval = false; // Drying keeps the vents closed between short openings.
    unsigned dryingFan = 0; // Fixed fan duty while a cycle runs; 0 is automatic.
    bool storageBlocked = false; // A fault needs attention before heat may start on its own again.
    void setRotation(Rotation mode) {
        rotation = mode;
        if (mode != Rotation::off) preferredRotation = mode;
    }

    unsigned rotationLimit() const { return fastRotation ? extendedRotationSpeed : maxRotationSpeed; }
    void setFastRotation(bool enabled) {
        fastRotation = enabled;
        if (rotationSpeed > rotationLimit()) rotationSpeed = rotationLimit();
    }

    bool custom() const { return profile == customProfile; }
    bool named() const { return savedProfile(profile); }
    const Filament& filament() const { return filaments[profile - firstSavedProfile]; }
    unsigned temperatureLimit() const { return highTemperature ? maxDryingTemperature : regularTemperatureLimit; }
    unsigned targetCelsius() const { return holdCelsius ? holdCelsius : dryingCelsius(); }
    unsigned dryingCelsius() const;
    unsigned maintenanceCelsius() const;
    unsigned durationSeconds() const;
    unsigned humidityTarget() const;
    unsigned storageTrigger() const; // %RH that starts a storage run now; 0 is off.
    unsigned storageMinutes() const;
    unsigned humidityHoldMinutes() const;
    DryingProgram program() const;
    bool hasProfile(unsigned index) const;
    bool setPowerOnProfile(unsigned index);
    bool customValid() const;
    bool valid() const;
    void setHighTemperature(bool enabled);

};

struct SavedCycle {
    Settings settings{};
    unsigned seconds = 0;
    unsigned totalSeconds = 0;
    unsigned effectiveSeconds = 0;
    bool powerOnBlocked = false;
};

struct Inputs {
    bool chamberValid = false;
    int filteredChamberTenths = 0;
    bool thermistorValid = false;
    bool lidOpen = false;
    bool fanPulse = false;
    unsigned ventFaults = 0;
    bool overTemperature = false;
    int thermistorTenths = 0;
    int humidityTenths = -1;
    int chamberTenths = 0;
    bool openAirPath = false;
};

enum class Phase { idle, warmStart, drying, paused, recovery, finished };
enum class Notice { none, lid, humidity, thermistor, fan, exhaust, inlet, heatTimeout, overTemperature, thermostat, storage, controller };
enum class Completion { time, humidity, humidityTimeLimit };
enum class StartResult { started, finished, waitingForSensors, closeLid, tooHot, unavailable };
enum class StartTrigger { manual, powerOn, lidClosed, storage };
enum class Mode : unsigned { timed, nonStop, maintenance, storage };

struct Outputs {
    VentTarget vents;
    bool fan;
    bool motor;
    bool lidDetection;
    std::uint8_t manualDuty;
    std::uint8_t ventMask = 3;
    bool diagnosticHeat = false;
    std::uint8_t motorSpeed = maxRotationSpeed;
};

class Cycle {
public:
    explicit Cycle(SavedCycle saved = {});
    void update(std::uint32_t now, const Inputs& inputs);
    StartResult start(std::uint32_t now, const Inputs& inputs, StartTrigger trigger = StartTrigger::manual);
    bool canStartOnPowerOn() const;
    unsigned powerOnProgramProfile() const;
    bool waitingForLid() const { return phase_ == Phase::paused && notice_ == Notice::lid; }
    void pause(std::uint32_t now);
    void stop();
    void acknowledge();
    void restoreDefaults();
    void setManualFan(unsigned percent, bool lidOpen);
    void selectProfile(unsigned profile);
    void deleteProfile(unsigned slot);
    bool saveProfile(unsigned slot, const Filament& filament);
    void selectCustom(unsigned temperature, unsigned minutes, unsigned humidity = 0, unsigned humidityHoldMinutes = 0);
    void thermostatFault(std::uint32_t now);
    unsigned totalSeconds() const { return totalSeconds_; }
    unsigned effectiveSeconds() const { return static_cast<unsigned>(effectiveMs_ / 1000); }
    unsigned elapsedSeconds() const { return static_cast<unsigned>(elapsedMs_ / 1000); }
    bool nonStop() const { return nonStop_; }
    void setNonStop(bool enabled) { if (phase_ == Phase::idle) nonStop_ = enabled; }
    Mode mode() const {
        if (!settings.holdCelsius) return nonStop_ ? Mode::nonStop : Mode::timed;
        return automatic_ ? Mode::storage : Mode::maintenance;
    }
    // Replaces any cycle with one that holds a temperature: 0 selects the one for the material.
    void beginHold(unsigned celsius, bool automatic);
    bool storageDue(std::uint32_t now, const Inputs& inputs);
    Completion completion() const { return completion_; }

    Settings settings{};
    Phase phase() const { return phase_; }
    Notice notice() const { return notice_; }
    bool running() const { return phase_ == Phase::drying || phase_ == Phase::warmStart; }
    bool cycleExists() const { return running() || phase_ == Phase::paused || phase_ == Phase::recovery; }
    bool optionsEditable() const {
        return phase_ == Phase::idle || (phase_ == Phase::paused && notice_ == Notice::none);
    }
    // A running cycle takes a new program; a held temperature is not one.
    bool programEditable() const { return optionsEditable() || (running() && !settings.holdCelsius); }
    bool manualFanAvailable() const { return optionsEditable() || running(); }
    unsigned manualFanDuty() const { return running() ? settings.dryingFan : manualFan_; }
    unsigned seconds() const;
    Outputs outputs(std::uint32_t now) const;
    SavedCycle snapshot() const;

private:
    bool shouldReportOverTemperature(const Inputs& inputs) const {
        // The unlock survives a restart, so only a target above the regular limit may come this close.
        return inputs.overTemperature && settings.targetCelsius() <= regularTemperatureLimit;
    }
    void advance(std::uint32_t now);
    void suspend(std::uint32_t now, Notice reason);
    void finish(Completion completion);
    void adjustProgram(const DryingProgram& previous);
    void selectPowerOnProgram();

    Phase phase_ = Phase::idle;
    Notice notice_ = Notice::none;
    VentTarget vents_ = VentTarget::hold;
    bool nonStop_ = false;
    bool automatic_ = false;
    std::uint32_t restAt_ = 0;
    std::uint32_t restMs_ = 10 * 60 * 1000; // After power-on; longer after a cycle.
    std::uint32_t humidAt_ = 0;
    unsigned totalSeconds_ = 0;
    std::uint64_t elapsedMs_ = 0;
    Completion completion_ = Completion::time;
    void trackExposure(unsigned elapsed, const Inputs& inputs, int target);
    std::uint64_t effectiveMs_ = 0;
    unsigned stableChamberMs_ = 0;
    unsigned stableHumidityMs_ = 0;
    bool previousChamberOk_ = false;
    bool previousHumidityOk_ = false;
    std::uint32_t lastTick_ = 0;
    std::uint32_t fanFeedbackAt_ = 0;
    std::uint32_t rotationAt_ = 0;
    std::uint32_t pausedAt_ = 0;
    std::uint32_t heatStartedAt_ = 0;
    bool timingWarmThermistor_ = false;
    std::uint32_t warmThermistorAt_ = 0;
    bool sawFanPulse_ = false;
    bool pendingVentClose_ = false;
    bool vented_ = false; // The vents have opened since the start.
    std::uint32_t ventAt_ = 0;
    bool powerOnBlocked_ = false;
    std::uint8_t manualFan_ = 0;
};

}  // namespace h1::cold

