#include "../esphome/components/h1ht_updater/h1ht_protocol.h"
#include <cassert>
#include <cstdio>

using h1ht::Telemetry;

static const std::string base =
    "chamber_C:24.5,heater_C:26.1,rh_pct:48.0,chamber_valid:1,heater_valid:1,rh_valid:1,"
    "lid_open:0,heat_on:0,fan_rpm_est:1800,fan_pwm_pct:42,exhaust_closed:1,inlet_closed:1,"
    "exhaust_fault:0,inlet_fault:0,target_C:55,remaining_s:120,duration_s:180,rh_target:20,"
    "hold_min:0,profile:0,rotation:0,notice:0,phase:2,remote_start:1,ack_id:4294967295,ack_code:1,ms:4294967295";
static const std::string extended =
    ",proto:3,armed:1,fan_set:0,rot_speed:100,rot_runs:2,rx_bad:0,rx_drop:0,rx_over:0,"
    "tx_abort:0,heat_ticks:4294967295,at_temp_s:0,disp_econ:0,backlight:1,fw_build:14,mode:0,precise:0,storage:0,vents:0";

static std::vector<uint8_t> frame(const std::string &body) {
    char suffix[10];
    std::snprintf(suffix, sizeof suffix, "*%04X\r\n", static_cast<unsigned>(h1ht::crc(body)));
    std::string packet = body + suffix;
    return {packet.begin(), packet.end()};
}
static std::string changed(const std::string &body, const std::string &key, const std::string &value) {
    const auto start = body.find(key + ":") + key.size() + 1;
    const auto end = body.find(',', start);
    auto copy = body;
    copy.replace(start, end == std::string::npos ? std::string::npos : end - start, value);
    return copy;
}

int main() {
    Telemetry t;
    assert(t.decode(frame(base)) && t.integer("ack_id") == UINT32_MAX);
    assert(t.decode(frame(base + extended)) && t.integer("fw_build") == 14u);
    assert(t.decode(frame(changed(base, "chamber_C", "-6.5"))));
    assert(t.decode(frame(base + extended + ",new_extension:whatever")));
    auto truncated = frame(base);
    truncated.resize(truncated.size() - 6);
    assert(!t.decode(truncated));
    auto corrupted = frame(base);
    corrupted[0] ^= 1u;
    assert(!t.decode(corrupted));
    for (const auto &bad : {"-1", "+0", "1.5", "1e2", "4294967296", "0x10", "1 ", " 1", ""}) {
        assert(!t.decode(frame(changed(base, "ack_id", bad))));
        assert(!t.decode(frame(changed(base + extended, "fw_build", bad))));
    }
    for (const auto &bad : {"2", "-1", "0.5", "01", "true"}) {
        assert(!t.decode(frame(changed(base, "heat_on", bad))));
        assert(!t.decode(frame(changed(base + extended, "armed", bad))));
    }
    for (const auto &bad : {"nan", "inf", "1e90", "20.5junk", ""}) {
        assert(!t.decode(frame(changed(base, "chamber_C", bad))));
    }
    assert(!t.decode(frame(changed(base + extended, "mode", "oops"))));
    assert(!t.decode(frame(changed(base + extended, "storage", "1.5"))));
    assert(!t.decode(frame(base + ",backlight:1")));
    assert(!t.decode(frame(base + ",phase:2")));
    assert(!t.decode(frame(changed(base, "chamber_C", std::string("20\0junk", 7)))));
    std::puts("Gateway telemetry and typed extension validation passed.");
}
