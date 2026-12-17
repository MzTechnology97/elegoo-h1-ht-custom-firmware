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
      if(n>15)return false; checksum=(checksum<<4)|n;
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
    for(auto key:{"chamber_C","heater_C","rh_pct","chamber_valid","heater_valid","rh_valid","lid_open","heat_on",
                 "fan_rpm_est","fan_pwm_pct","exhaust_closed","inlet_closed","exhaust_fault","inlet_fault",
                 "target_C","remaining_s","duration_s","rh_target","hold_min","profile","rotation","notice",
                 "phase","remote_start","ack_id","ack_code","ms"}) {
      auto it=values.find(key); if(it==values.end())return false;
      char *e=nullptr; double v=strtod(it->second.c_str(),&e);
      if(!e||*e||!std::isfinite(v))return false;
    }
    if (values.count("proto")) {
      for (auto key : {"proto","armed","fan_set","rot_speed","rot_runs","rx_bad","rx_drop","rx_over","tx_abort","heat_ticks","at_temp_s"}) {
        auto it=values.find(key); if(it==values.end() || it->second.empty()) return false;
        for(char c:it->second) if(c<'0'||c>'9') return false;
        char* end=nullptr; unsigned long long n=strtoull(it->second.c_str(),&end,10);
        if(*end || n>UINT32_MAX) return false;
      }
    }
    if (values.count("disp_econ") || values.count("backlight")) {
      for (auto key : {"disp_econ","backlight"}) {
        auto it=values.find(key);
        if(it==values.end() || (it->second!="0" && it->second!="1")) return false;
      }
    }
    return true;
  }
  bool has(const char* key) const {return values.count(key)!=0;}
  float get(const char* key) const {return strtof(values.at(key).c_str(),nullptr);}
  uint32_t integer(const char* key) const {return static_cast<uint32_t>(strtoul(values.at(key).c_str(),nullptr,10));}
};
}
