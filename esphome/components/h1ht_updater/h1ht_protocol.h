#pragma once
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <string>
#include <map>
#include <vector>

namespace h1ht {
inline uint16_t crc(const std::string &body) {
  uint16_t value=0xffff;
  for (unsigned char c:body) {
    value=static_cast<uint16_t>(value^(c<<8));
    for (unsigned i=0;i<8;i++) value=static_cast<uint16_t>((value<<1)^((value&0x8000)?0x1021:0));
  }
  return value;
}
inline std::string frame(uint32_t id,const std::string &verb,unsigned arg) {
  auto body=std::to_string(id)+","+verb+","+std::to_string(arg);
  char suffix[10];
  snprintf(suffix,sizeof suffix,"*%04X\n",static_cast<unsigned>(crc(body)));
  return "@"+body+suffix;
}
// Wi-Fi state for the dryer display: $ip,rssi,home_assistant,name*CRC.
inline std::string network_frame(uint32_t ip,int rssi,bool home_assistant,const std::string &name) {
  auto body=std::to_string(ip)+","+std::to_string(rssi)+(home_assistant?",1,":",0,");
  for(size_t i=0;i<name.size()&&i<32;i++) body+=name[i]>=' '&&name[i]<='~'&&name[i]!='*'?name[i]:'?';
  char suffix[10];
  snprintf(suffix,sizeof suffix,"*%04X\n",static_cast<unsigned>(crc(body)));
  return "$"+body+suffix;
}
struct Telemetry {
  std::map<std::string,std::string> values;
  bool decode(const std::vector<uint8_t>& bytes) {
    values.clear();
    if(bytes.size()>704 || bytes.empty() || bytes.back()!='\n') return false;
    std::string line(bytes.begin(),bytes.end());
    while(!line.empty() && (line.back()=='\r'||line.back()=='\n')) line.pop_back();
    auto star=line.rfind('*');
    if(star==std::string::npos || line.size()-star!=5) return false;
    unsigned checksum=0;
    for(size_t i=star+1;i<line.size();i++){
      char c=line[i]; unsigned n=c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:16;
      if(n>15)return false;
      checksum=(checksum<<4)|n;
    }
    auto body=line.substr(0,star);
    if(crc(body)!=checksum || body.rfind("chamber_C:",0)!=0) return false;
    size_t pos=0;
    while(pos<body.size()){
      auto end=body.find(',',pos); if(end==std::string::npos)end=body.size();
      auto split=body.find(':',pos);
      if(split==std::string::npos||split>=end||split==pos||split+1==end)return false;
      if(!values.emplace(body.substr(pos,split-pos),body.substr(split+1,end-split-1)).second)return false;
      pos=end+1;
    }
    // The firmware emits real-valued sensor readings and unsigned decimal
    // counters/enum values. Validate the type that the YAML actually consumes.
    // Unknown extension keys remain allowed for forward compatibility.
    for (auto key : {"chamber_C", "heater_C", "rh_pct"}) {
      auto it = values.find(key);
      if (it == values.end()) return false;
      const auto &text = it->second;
      char *end = nullptr;
      const float value = strtof(text.c_str(), &end);
      if (end != text.c_str() + text.size() || end == text.c_str() || !std::isfinite(value)) return false;
    }
    const auto unsigned_field = [this](const char *key, bool boolean = false) {
      auto it = values.find(key);
      if (it == values.end() || it->second.empty()) return false;
      uint32_t value = 0;
      for (char c : it->second) {
        if (c < '0' || c > '9') return false;
        const auto digit = static_cast<uint32_t>(c - '0');
        if (value > (UINT32_MAX - digit) / 10u) return false;
        value = value * 10u + digit;
      }
      return !boolean || (it->second == "0" || it->second == "1");
    };
    for (auto key : {"chamber_valid", "heater_valid", "rh_valid", "lid_open", "heat_on",
                    "exhaust_closed", "inlet_closed", "exhaust_fault", "inlet_fault", "remote_start"}) {
      if (!unsigned_field(key, true)) return false;
    }
    for (auto key : {"fan_rpm_est", "fan_pwm_pct", "target_C", "remaining_s", "duration_s",
                    "rh_target", "hold_min", "profile", "rotation", "notice", "phase",
                    "ack_id", "ack_code", "ms"}) {
      if (!unsigned_field(key)) return false;
    }
    if (values.count("proto")) {
      for (auto key : {"proto", "fan_set", "rot_speed", "rot_runs", "rx_bad", "rx_drop", "rx_over",
                      "tx_abort", "heat_ticks", "at_temp_s"}) {
        if (!unsigned_field(key)) return false;
      }
      if (!unsigned_field("armed", true)) return false;
    }
    if (values.count("disp_econ") || values.count("backlight")) {
      if (!unsigned_field("disp_econ", true) || !unsigned_field("backlight", true)) return false;
    }
    for (auto key : {"fw_build", "mode", "storage"}) {
      if (values.count(key) && !unsigned_field(key)) return false;
    }
    for (auto key : {"precise", "vents"}) {
      if (values.count(key) && !unsigned_field(key, true)) return false;
    }
    return true;
  }
  bool has(const char* key) const {return values.count(key)!=0;}
  float get(const char* key) const {return strtof(values.at(key).c_str(),nullptr);}
  uint32_t integer(const char* key) const {return static_cast<uint32_t>(strtoul(values.at(key).c_str(),nullptr,10));}
};
}
