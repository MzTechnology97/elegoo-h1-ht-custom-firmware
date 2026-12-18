#include "cycle.hpp"

namespace h1::cold {
namespace {
constexpr unsigned fanTimeoutMs = 1500;
constexpr unsigned pauseCloseMs = 5000;
constexpr unsigned rotationMs = 60000;
constexpr unsigned rotationWindowMs = 10 * 60000;
// Use the heater's first soak band and duration to qualify a warm exhaust path.
constexpr int ventWarmupMarginTenths = 40;
constexpr unsigned ventQualificationMs = 8000;
constexpr unsigned ventOpenMs = 6 * 60 * 1000;
constexpr unsigned ventPeriodMs = 30 * 60 * 1000;
constexpr unsigned heatTimeoutMs = 3600000;
constexpr int heatTimeoutMarginTenths = 50;
constexpr unsigned chamberQualificationMs = 5 * 60 * 1000;
constexpr unsigned maxObservationGapMs = 300; // Same maximum gap as the output lease.
constexpr int humidityToleranceTenths = 20;
constexpr unsigned storageDebounceMs = 5 * 60 * 1000;
// Warm air reads low humidity, so the chamber must cool before the next decision.
constexpr unsigned storageRestMs = 2 * 60 * 60 * 1000;
constexpr unsigned storageCapExtraMs = 2 * 60 * 60 * 1000; // A run that cannot reach temperature still ends.

bool validProgram(unsigned temperature, unsigned minutes, unsigned humidity, unsigned humidityHoldMinutes) {
    return temperature >= customTemperatureMin && temperature <= maxDryingTemperature &&
           (temperature - customTemperatureMin) % customTemperatureStep == 0 &&
           minutes >= customTimeStepMinutes && minutes <= customTimeMaxMinutes &&
           minutes % customTimeStepMinutes == 0 && humidity < 100 && humidityHoldMinutes % customTimeStepMinutes == 0 &&
           (humidityHoldMinutes == 0 || (humidity && humidityHoldMinutes < minutes));
}
}

bool Filament::valid() const {
    return name[profileNameLength] == 0 && validProgram(temperature, minutes, humidity, humidityHoldMinutes);
}

unsigned Settings::dryingCelsius() const {
    auto requested = customTemperature;
    if (named()) requested = filament().temperature;
    else if (const auto* preset = builtInPreset(profile)) requested = static_cast<unsigned>(preset->celsius);
    return requested > temperatureLimit() ? temperatureLimit() : requested;
}

unsigned Settings::maintenanceCelsius() const {
    if (const auto* preset = builtInPreset(profile)) return preset->maintenance;
    const auto drying = dryingCelsius();
    if (drying < customTemperatureMin + 15) return customTemperatureMin;
    return drying - 15 > maintenanceMax ? maintenanceMax : drying - 15;
}

unsigned Settings::durationSeconds() const {
    if (named()) return filament().minutes * 60;
    return custom() ? customMinutes * 60 : presetSeconds;
}

unsigned Settings::storageTrigger() const {
    if (storageHumidity != storageByMaterial) return storageHumidity;
    if (const auto* preset = builtInPreset(profile)) return preset->storage;
    // Custom and saved profiles: 10 %RH above their drying target, else 30 %RH.
    const auto target = humidityTarget();
    if (!target) return 30;
    const auto level = (target + 10 + storageHumidityStep - 1) / storageHumidityStep * storageHumidityStep;
    return level < 15 ? 15 : level > storageHumidityMax ? storageHumidityMax : level;
}

unsigned Settings::storageMinutes() const {
    const auto* preset = builtInPreset(profile);
    return storageHumidity == storageByMaterial && preset ? preset->storageMinutes : storageRunMinutes;
}

unsigned Settings::humidityTarget() const {
    if (named()) return filament().humidity;
    if (const auto* preset = builtInPreset(profile)) return preset->humidity;
    return customHumidity;
}

unsigned Settings::humidityHoldMinutes() const {
    if (named()) return filament().humidityHoldMinutes;
    if (builtInPreset(profile)) return presetHumidityHoldMinutes;
    return customHumidityHoldMinutes;
}

DryingProgram Settings::program() const {
    return {dryingCelsius(), durationSeconds() / 60, humidityTarget(), humidityHoldMinutes(), profile};
}

bool Settings::hasProfile(unsigned index) const {
    return index < firstSavedProfile || builtInPreset(index) ||
           (savedProfile(index) && filaments[index - firstSavedProfile].exists());
}

bool Settings::setPowerOnProfile(unsigned index) {
    if (index != powerOnOff && index != powerOnLast && (index == customProfile || !hasProfile(index))) {
        return false;
    }
    powerOnProfile = index;
    return true;
}

bool Settings::customValid() const {
    return validProgram(customTemperature, customMinutes, customHumidity, customHumidityHoldMinutes);
}

bool Settings::valid() const {
    if (!hasProfile(profile) || !customValid() ||
        volume > 100 || displayTimeout >= sleepMinutes.size() || (soundMask & ~allSounds)) return false;
    if (rotationSpeed < minRotationSpeed || rotationSpeed > rotationLimit() ||
        (rotationSpeed - minRotationSpeed) % rotationSpeedStep ||
        !rotationRuns || rotationRuns > maxRotationRuns) return false;
    if (storageHumidity != storageByMaterial && (storageHumidity > storageHumidityMax || storageHumidity % storageHumidityStep)) {
        return false;
    }
    if (dryingFan > 100 || (dryingFan && dryingFan < minDryingFan)) return false;
    if (powerOnProfile != powerOnOff && powerOnProfile != powerOnLast &&
        (powerOnProfile == customProfile || !hasProfile(powerOnProfile))) return false;
    if (lastProgram.profile != powerOnOff &&
        (lastProgram.profile >= profileCount ||
         !validProgram(lastProgram.temperature, lastProgram.minutes, lastProgram.humidity, lastProgram.humidityHoldMinutes))) {
        return false;
    }
    for (const auto& item : filaments) {
        if (!item.valid()) return false;
    }
    return true;
}

void Settings::setHighTemperature(bool enabled) {
    highTemperature = enabled;
}

Cycle::Cycle(SavedCycle saved) : settings(saved.settings), powerOnBlocked_(saved.powerOnBlocked) {
    if (saved.seconds != 0) {
        phase_ = Phase::recovery;
        effectiveMs_ = saved.effectiveSeconds * 1000;
        totalSeconds_ = saved.totalSeconds ? saved.totalSeconds : settings.durationSeconds();
        elapsedMs_ = (totalSeconds_ - saved.seconds) * 1000;
    }
}

unsigned Cycle::seconds() const {
    if (nonStop_ || phase_ == Phase::finished) return 0;
    if (phase_ == Phase::idle) return settings.durationSeconds();
    const auto elapsed = elapsedSeconds();
    return elapsed < totalSeconds_ ? totalSeconds_ - elapsed : 0;
}

SavedCycle Cycle::snapshot() const {
    // Non-stop runs require a fresh manual start after power loss, even with auto-start enabled.
    const unsigned remaining = cycleExists() && notice_ != Notice::thermostat ? seconds() : 0;
    const bool blockRestart = powerOnBlocked_ || (nonStop_ && !automatic_ && cycleExists()) ||
                              (phase_ == Phase::paused && !waitingForLid());
    return {settings, remaining, remaining ? totalSeconds_ : 0u, remaining ? effectiveSeconds() : 0u, blockRestart};
}

void Cycle::adjustProgram(const DryingProgram& previous) {
    if (phase_ != Phase::paused && !running()) return;
    if (settings.dryingCelsius() != previous.temperature) {
        effectiveMs_ = 0;
        stableChamberMs_ = stableHumidityMs_ = 0;
        heatStartedAt_ = lastTick_;
    }
    if (running() && !nonStop_) settings.lastProgram = settings.program();
    if (nonStop_) return;

    const unsigned duration = settings.durationSeconds();
    if (duration == previous.minutes * 60 && (!settings.humidityTarget() || totalSeconds_ == duration)) return;
    totalSeconds_ = duration;
}

void Cycle::selectProfile(unsigned profile) {
    if (!optionsEditable() || !settings.hasProfile(profile) || settings.profile == profile) return;
    const auto previous = settings.program();
    settings.profile = profile;
    if (settings.holdCelsius) settings.holdCelsius = settings.maintenanceCelsius();
    adjustProgram(previous);
}

void Cycle::deleteProfile(unsigned slot) {
    if (!optionsEditable() || slot >= settings.filaments.size()) return;
    const auto profile = firstSavedProfile + slot;
    if (settings.profile == profile) selectProfile(0);
    if (settings.powerOnProfile == profile) settings.powerOnProfile = powerOnOff;
    settings.filaments[slot] = {};
}

bool Cycle::saveProfile(unsigned slot, const Filament& item) {
    if (!optionsEditable() || slot >= settings.filaments.size() || !item.exists() ||
        !item.valid() || item.temperature > settings.temperatureLimit()) return false;
    const auto previous = settings.program();
    settings.filaments[slot] = item;
    settings.profile = firstSavedProfile + slot;
    adjustProgram(previous);
    return true;
}

void Cycle::selectCustom(unsigned temperature, unsigned minutes, unsigned humidity, unsigned humidityHoldMinutes) {
    if (!programEditable()) return;
    if (!validProgram(temperature, minutes, humidity, humidityHoldMinutes) || temperature > settings.temperatureLimit()) return;
    const auto previous = settings.program();
    settings.profile = customProfile;
    settings.customTemperature = temperature;
    settings.customMinutes = minutes;
    settings.customHumidity = humidity;
    settings.customHumidityHoldMinutes = humidityHoldMinutes;
    adjustProgram(previous);
}

bool Cycle::canStartOnPowerOn() const {
    if (nonStop_ || powerOnBlocked_ || (phase_ != Phase::idle && phase_ != Phase::recovery)) return false;
    if (phase_ == Phase::recovery) return true;
    const auto preset = settings.powerOnProfile;
    if (preset == powerOnLast) return phase_ == Phase::recovery || settings.lastProgram.profile != powerOnOff;
    return preset != customProfile && settings.hasProfile(preset);
}

void Cycle::selectPowerOnProgram() {
    if (phase_ == Phase::recovery) return;
    if (settings.powerOnProfile != powerOnLast) {
        const auto rotation = settings.rotation;
        stop();
        settings.setRotation(rotation);
        selectProfile(settings.powerOnProfile);
    } else if (phase_ == Phase::idle) {
        auto last = settings.lastProgram;
        if (last.temperature > settings.temperatureLimit()) last.temperature = settings.temperatureLimit();
        if (settings.hasProfile(last.profile)) selectProfile(last.profile);
        if (settings.profile != last.profile || !settings.program().matches(last)) {
            selectCustom(last.temperature, last.minutes, last.humidity, last.humidityHoldMinutes);
        }
    }
}

unsigned Cycle::powerOnProgramProfile() const {
    if (!canStartOnPowerOn()) return settings.profile;
    auto preview = *this;
    preview.selectPowerOnProgram();
    return preview.settings.profile;
}

StartResult Cycle::start(std::uint32_t now, const Inputs& inputs, StartTrigger trigger) {
    if (phase_ != Phase::idle && phase_ != Phase::paused && phase_ != Phase::recovery) {
        return StartResult::unavailable;
    }
    if (trigger == StartTrigger::powerOn && !canStartOnPowerOn()) return StartResult::unavailable;
    if (trigger == StartTrigger::lidClosed && !waitingForLid()) return StartResult::unavailable;
    if (notice_ == Notice::thermostat) return StartResult::unavailable;
    if (phase_ == Phase::paused && !nonStop_ && !seconds()) {
        finish(settings.humidityTarget() ? Completion::humidityTimeLimit : Completion::time);
        return StartResult::finished;
    }
    if (shouldReportOverTemperature(inputs)) return StartResult::tooHot;
    if (inputs.lidOpen && (settings.lidDetection || trigger != StartTrigger::manual)) return StartResult::closeLid;
    if (!inputs.chamberValid || !inputs.thermistorValid) return StartResult::waitingForSensors;
    if (trigger != StartTrigger::manual && inputs.ventFaults) return StartResult::unavailable;
    if (trigger == StartTrigger::powerOn && phase_ == Phase::recovery &&
        (!settings.lidDetection || inputs.humidityTenths < 0)) return StartResult::unavailable;

    if (trigger == StartTrigger::powerOn) selectPowerOnProgram();
    const bool freshStart = phase_ == Phase::idle;
    if (freshStart) {
        totalSeconds_ = nonStop_ ? 0 : settings.durationSeconds();
        elapsedMs_ = effectiveMs_ = 0;
    }
    if (!nonStop_) settings.lastProgram = settings.program();
    powerOnBlocked_ = settings.storageBlocked = false;
    const int target = static_cast<int>(settings.targetCelsius()) * 10;
    const bool warm = inputs.filteredChamberTenths >= target || inputs.thermistorTenths >= target;
    phase_ = warm ? Phase::warmStart : Phase::drying;
    vents_ = warm ? VentTarget::open : VentTarget::closed;
    vented_ = warm;
    ventAt_ = now;
    notice_ = Notice::none;
    lastTick_ = rotationAt_ = fanFeedbackAt_ = heatStartedAt_ = now;
    stableChamberMs_ = stableHumidityMs_ = 0;
    previousChamberOk_ = previousHumidityOk_ = false;
    timingWarmThermistor_ = false;
    sawFanPulse_ = pendingVentClose_ = false;
    manualFan_ = 0;
    return StartResult::started;
}

void Cycle::advance(std::uint32_t now) {
    if (!running()) return;
    elapsedMs_ += now - lastTick_;
    lastTick_ = now;
    if (!nonStop_ && elapsedMs_ >= totalSeconds_ * 1000) {
        finish(settings.humidityTarget() ? Completion::humidityTimeLimit : Completion::time);
    }
}

void Cycle::finish(Completion completion) {
    completion_ = completion;
    settings.setRotation(Rotation::off);
    phase_ = Phase::finished;
    vents_ = VentTarget::closed;
    manualFan_ = 0;
}

void Cycle::thermostatFault(std::uint32_t now) {
    if (running()) suspend(now, Notice::thermostat);
}

void Cycle::suspend(std::uint32_t now, Notice reason) {
    phase_ = Phase::paused;
    notice_ = reason;
    if (reason != Notice::none && reason != Notice::lid) powerOnBlocked_ = settings.storageBlocked = true;
    pendingVentClose_ = reason == Notice::none;
    if (!pendingVentClose_) vents_ = VentTarget::closed;
    pausedAt_ = now;
}

void Cycle::pause(std::uint32_t now) {
    advance(now);
    if (running()) suspend(now, Notice::none);
}

void Cycle::stop() {
    elapsedMs_ = effectiveMs_ = 0;
    nonStop_ = automatic_ = false;
    settings.holdCelsius = 0;
    settings.setRotation(Rotation::off);
    phase_ = Phase::idle;
    notice_ = Notice::none;
    vents_ = VentTarget::closed;
    pendingVentClose_ = false;
    manualFan_ = 0;
}

void Cycle::beginHold(unsigned celsius, bool automatic) {
    stop(); // Also stops rotation: the spool may be feeding a printer.
    nonStop_ = true;
    automatic_ = automatic;
    settings.holdCelsius = celsius ? celsius : settings.maintenanceCelsius();
    if (settings.holdCelsius > regularTemperatureLimit) settings.setHighTemperature(true);
}

bool Cycle::storageDue(std::uint32_t now, const Inputs& inputs) {
    if (cycleExists()) {
        restAt_ = now;
        restMs_ = storageRestMs;
    }
    const auto trigger = settings.storageTrigger();
    if (cycleExists() || !trigger || settings.storageBlocked || manualFan_ || inputs.lidOpen ||
        !inputs.chamberValid || !inputs.thermistorValid || inputs.overTemperature || inputs.ventFaults ||
        inputs.humidityTenths < static_cast<int>(trigger) * 10) {
        humidAt_ = now;
        return false;
    }
    if (now - restAt_ < restMs_ || now - humidAt_ < storageDebounceMs) return false;
    humidAt_ = now; // A start that fails is retried after the next debounce.
    return true;
}

void Cycle::acknowledge() {
    settings.storageBlocked = false;
    notice_ = Notice::none;
    if (phase_ == Phase::finished) stop();
}

void Cycle::restoreDefaults() {
    stop();
    settings = {};
    powerOnBlocked_ = false;
}

void Cycle::setManualFan(unsigned percent, bool lidOpen) {
    if (running()) {
        if (!percent || (percent >= minDryingFan && percent <= 100)) settings.dryingFan = percent;
    } else if (manualFanAvailable() && percent <= 100) {
        manualFan_ = lidOpen && settings.lidDetection ? 0 : static_cast<std::uint8_t>(percent);
    }
}

void Cycle::update(std::uint32_t now, const Inputs& inputs) {
    const unsigned elapsed = now - lastTick_;
    const bool lidPause = inputs.lidOpen && settings.lidDetection;
    const bool reportOverTemperature = shouldReportOverTemperature(inputs);
    if (lidPause) manualFan_ = 0;
    if (waitingForLid()) {
        if (reportOverTemperature) suspend(now, Notice::overTemperature);
        else if (inputs.ventFaults & 1u) suspend(now, Notice::exhaust);
        else if (inputs.ventFaults & 2u) suspend(now, Notice::inlet);
    }
    if (phase_ == Phase::paused && pendingVentClose_ &&
        (lidPause || now - pausedAt_ >= pauseCloseMs)) {
        vents_ = VentTarget::closed;
        pendingVentClose_ = false;
    }
    if (!running()) return;

    if (inputs.fanPulse) {
        sawFanPulse_ = true;
        fanFeedbackAt_ = now;
    }
    const int target = static_cast<int>(settings.targetCelsius()) * 10;
    if (inputs.lidOpen) heatStartedAt_ = now;
    const bool chamberAtTarget = inputs.filteredChamberTenths >= target;
    if (phase_ == Phase::drying && vented_) {
        // Held temperatures are chosen for open vents.
        if (settings.ventInterval && !settings.holdCelsius) {
            if (now - ventAt_ >= ventPeriodMs) ventAt_ = now;
            vents_ = now - ventAt_ < ventOpenMs ? VentTarget::open : VentTarget::closed;
        } else {
            vents_ = VentTarget::open;
            ventAt_ = now - ventOpenMs; // Turning the interval on closes them at once.
        }
    } else if (phase_ == Phase::drying) {
        if (inputs.thermistorTenths < target - ventWarmupMarginTenths) {
            timingWarmThermistor_ = false;
        } else if (!timingWarmThermistor_) {
            timingWarmThermistor_ = true;
            warmThermistorAt_ = now;
        }
        if (chamberAtTarget || (timingWarmThermistor_ && now - warmThermistorAt_ >= ventQualificationMs)) {
            vents_ = VentTarget::open;
            vented_ = true;
            ventAt_ = now;
        }
    }
    if (inputs.thermistorValid && !inputs.lidOpen) {
        // A hot chamber can legitimately keep the heater off, including on warm starts.
        const bool chamberWarm = inputs.chamberValid && inputs.humidityTenths >= 0 &&
                                 inputs.chamberTenths >= target - 20 && inputs.filteredChamberTenths >= target - 20;
        if (chamberWarm || inputs.thermistorTenths >= target - heatTimeoutMarginTenths) heatStartedAt_ = now;
    }

    Notice reason = Notice::none;
    if (reportOverTemperature) reason = Notice::overTemperature;
    else if (!inputs.thermistorValid) reason = Notice::thermistor;
    else if (!inputs.chamberValid) reason = Notice::humidity;
    else if (inputs.ventFaults & 1u) reason = Notice::exhaust;
    else if (inputs.ventFaults & 2u) reason = Notice::inlet;
    else if (lidPause) reason = Notice::lid;
    else if (now - fanFeedbackAt_ >= fanTimeoutMs) reason = Notice::fan;
    else if (now - heatStartedAt_ >= heatTimeoutMs) {
        reason = Notice::heatTimeout;
    }
    if (reason != Notice::none) {
        // Surface a fault even on the last tick. A confirmed resume can finish the remainder.
        elapsedMs_ += elapsed;
        if (!nonStop_ && elapsedMs_ >= totalSeconds_ * 1000) elapsedMs_ = totalSeconds_ * 1000 - 1;
        suspend(now, reason);
        return;
    }

    advance(now);
    if (!running()) return;
    // Rebase before the millisecond clock wraps on long runs.
    const auto rotationElapsed = now - rotationAt_;
    if (rotationElapsed >= rotationWindowMs) rotationAt_ = now - rotationElapsed % rotationWindowMs;
    trackExposure(elapsed, inputs, target);
    const auto storageRunMs = settings.storageMinutes() * 60000;
    if (automatic_ && (effectiveMs_ >= storageRunMs || elapsedMs_ >= storageRunMs + storageCapExtraMs)) {
        stop();
        return;
    }

    if (phase_ == Phase::warmStart && !chamberAtTarget && inputs.thermistorTenths < target) {
        phase_ = Phase::drying;
        rotationAt_ = now;
        // The vents stay open once driven open during a warm start.
    }
}

void Cycle::trackExposure(unsigned elapsed, const Inputs& inputs, int target) {
    if (elapsed > maxObservationGapMs) {
        stableChamberMs_ = stableHumidityMs_ = 0;
        previousChamberOk_ = previousHumidityOk_ = false;
    }
    const bool warm = phase_ == Phase::drying && !inputs.lidOpen && inputs.humidityTenths >= 0 && inputs.openAirPath &&
                      inputs.chamberTenths >= target - 20 && inputs.chamberTenths <= target + 20 &&
                      inputs.filteredChamberTenths >= target - 20 && inputs.filteredChamberTenths <= target + 20;
    if (warm && previousChamberOk_) {
        const unsigned needed = chamberQualificationMs - stableChamberMs_;
        const unsigned settling = elapsed < needed ? elapsed : needed;
        stableChamberMs_ += settling;
        effectiveMs_ += elapsed - settling;
    } else {
        stableChamberMs_ = 0;
    }
    previousChamberOk_ = warm;
    if (nonStop_) return;
    const unsigned holdMinutes = settings.humidityHoldMinutes();
    const auto humidityCeiling = static_cast<int>(settings.humidityTarget()) * 10 + humidityToleranceTenths;
    const bool dry = holdMinutes && phase_ == Phase::drying && !inputs.lidOpen &&
                     inputs.humidityTenths >= 0 && inputs.humidityTenths <= humidityCeiling;
    stableHumidityMs_ = dry && previousHumidityOk_ ? stableHumidityMs_ + elapsed : 0;
    previousHumidityOk_ = dry;
    if (dry && stableHumidityMs_ >= holdMinutes * 60 * 1000) {
        finish(Completion::humidity);
    }
}

Outputs Cycle::outputs(std::uint32_t now) const {
    const bool continuous = settings.rotation == Rotation::continuous;
    const bool rotate = continuous ||
                        (settings.rotation == Rotation::interval &&
                         (now - rotationAt_) % (rotationWindowMs / settings.rotationRuns) < rotationMs);
    return {vents_, running() || manualFan_, phase_ == Phase::drying && sawFanPulse_ && rotate,
            settings.lidDetection, static_cast<std::uint8_t>(manualFanDuty()), 3, false,
            static_cast<std::uint8_t>(continuous ? settings.rotationSpeed : maxRotationSpeed)};
}

}  // namespace h1::cold

