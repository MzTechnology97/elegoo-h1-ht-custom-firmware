#pragma once
#include <cstdint>
#include <cstring>
namespace h1::cold::remote {
enum class Verb : unsigned { start, pause, resume, stop, temperature, duration, humidity, hold, profile, rotation, fan, rotation_speed, rotation_runs, program, display, update, install, non_stop, precision, maintain, storage, vents };
enum class Result : unsigned { none, ok, busy, range, unsafe, local_confirmation, failed };
struct Command { std::uint32_t id = 0; Verb verb = Verb::stop; unsigned arg = 0; };
inline std::uint16_t crc(const char* begin, const char* end) {
    std::uint16_t value = 0xffff;
    while (begin != end) {
        value = static_cast<std::uint16_t>(value ^ (static_cast<unsigned char>(*begin++) << 8));
        for (unsigned i=0; i<8; ++i)
            value = static_cast<std::uint16_t>((value << 1) ^ ((value & 0x8000) ? 0x1021 : 0));
    }
    return value;
}
inline bool number(const char*& p, const char* end, std::uint32_t& n) {
    n=0;
    if (p==end || *p<'0' || *p>'9') return false;
    while (p!=end && *p>='0' && *p<='9') {
        const auto digit=static_cast<unsigned>(*p++-'0');
        if (n>(UINT32_MAX-digit)/10) return false;
        n=n*10+digit;
    }
    return true;
}
// Atomic program: temperature steps (4 bits), duration steps (8), RH (7), hold steps (8).
struct Program { unsigned temperature, minutes, humidity, hold; };
inline bool unpackProgram(unsigned packed, Program& p) {
    if (packed >> 27) return false;
    p = {45 + 5*(packed & 15u), 30*((packed >> 4) & 255u),
         (packed >> 12) & 127u, 30*((packed >> 19) & 255u)};
    return p.temperature <= 100 && p.minutes >= 30 && p.minutes <= 5760 &&
           p.humidity < 100 && (!p.hold || (p.humidity && p.hold < p.minutes));
}
// Returns the asterisk before a matching checksum of everything after the first character.
inline const char* checkedEnd(const char* line) {
    const auto* star=std::strchr(line,'*');
    if (!star || std::strlen(star+1)!=4) return nullptr;
    unsigned checksum=0;
    for (auto p=star+1; *p; ++p) {
        const unsigned digit = *p>='0' && *p<='9' ? static_cast<unsigned>(*p-'0') :
            (*p>='A' && *p<='F' ? static_cast<unsigned>(*p-'A'+10) : 16u);
        if (digit>15) return nullptr;
        checksum=(checksum<<4)|digit;
    }
    return crc(line+1,star)==checksum ? star : nullptr;
}
// Update block: #offset,base64*CRC with whole 32-bit words.
struct Data { std::uint32_t offset; unsigned length; std::uint8_t bytes[192]; };
inline constexpr unsigned dataLineCapacity = 1+10+1+sizeof(Data::bytes)/3*4+5;
inline bool parseData(const char* line, Data& out) {
    const auto* star = *line=='#' ? checkedEnd(line) : nullptr;
    auto p=line+1;
    if (!star || !number(p,star,out.offset) || p==star || *p++!=',' || (star-p)%4) return false;
    out.length=0;
    while (p!=star) {
        unsigned group=0, padding=0;
        for (unsigned i=0;i<4;++i) {
            const char c=*p++;
            unsigned value=0;
            if (c>='A' && c<='Z') value=static_cast<unsigned>(c-'A');
            else if (c>='a' && c<='z') value=static_cast<unsigned>(c-'a'+26);
            else if (c>='0' && c<='9') value=static_cast<unsigned>(c-'0'+52);
            else if (c=='+') value=62;
            else if (c=='/') value=63;
            else if (c=='=' && i>1 && p+(3-i)==star) { ++padding; group<<=6; continue; }
            else return false;
            if (padding) return false;
            group=(group<<6)|value;
        }
        if (out.length+3-padding>sizeof out.bytes) return false;
        for (unsigned i=0;i<3-padding;++i) out.bytes[out.length++]=static_cast<std::uint8_t>(group>>(16-8*i));
    }
    return out.length && out.length%4==0 && out.offset%4==0;
}
// ESP state for the display: $ip,rssi,home_assistant,name*CRC. The signal is in -dBm; 0 means no Wi-Fi.
struct Network { std::uint32_t ip=0, rssi=0, homeAssistant=0; char name[33]{}; };
inline bool parseNetwork(const char* line, Network& out) {
    const auto* star = *line=='$' ? checkedEnd(line) : nullptr;
    auto p=line+1;
    Network n;
    if (!star || !number(p,star,n.ip) || p==star || *p++!=',' || !number(p,star,n.rssi) || n.rssi>127 ||
        p==star || *p++!=',' || !number(p,star,n.homeAssistant) || n.homeAssistant>1 || p==star || *p++!=',' ||
        static_cast<unsigned>(star-p)>=sizeof n.name) return false;
    std::memcpy(n.name,p,static_cast<unsigned>(star-p));
    out=n;
    return true;
}
inline bool parse(const char* line, Command& out) {
    const auto* star = *line=='@' ? checkedEnd(line) : nullptr;
    if (!star) return false;
    auto p=line+1; std::uint32_t id=0,arg=0;
    if (!number(p,star,id) || !id || p==star || *p++!=',') return false;
    const auto* name=p;
    while (p!=star && *p!=',') ++p;
    const auto length=static_cast<unsigned>(p-name);
    if (p==star) return false;
    ++p;
    if (!number(p,star,arg) || p!=star) return false;
    constexpr const char* names[]={"START","PAUSE","RESUME","STOP","TEMP","TIME","RH","HOLD","PROFILE","ROTATION","FAN","ROT_SPEED","ROT_RUNS","PROGRAM","DISPLAY","UPDATE","INSTALL","NONSTOP","PRECISION","MAINTAIN","STORAGE","VENTS"};
    for (unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i) {
        if (std::strlen(names[i])==length && std::memcmp(name,names[i],length)==0) {
            if (i<4 && arg!=0) return false;
            out={id,static_cast<Verb>(i),arg};
            return true;
        }
    }
    return false;
}
}
