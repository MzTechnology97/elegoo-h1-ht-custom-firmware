#pragma once
#include <cstdint>
#include <cstring>
namespace h1::cold::remote {
enum class Verb : unsigned { start, pause, resume, stop, temperature, duration, humidity, hold, profile, rotation };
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
inline bool parse(const char* line, Command& out) {
    if (*line!='@') return false;
    const auto* star=std::strchr(line,'*');
    if (!star || std::strlen(star+1)!=4) return false;
    unsigned checksum=0;
    for (auto p=star+1; *p; ++p) {
        const unsigned digit = *p>='0' && *p<='9' ? static_cast<unsigned>(*p-'0') :
            (*p>='A' && *p<='F' ? static_cast<unsigned>(*p-'A'+10) : 16u);
        if (digit>15) return false;
        checksum=(checksum<<4)|digit;
    }
    if (crc(line+1,star)!=checksum) return false;
    auto p=line+1; std::uint32_t id=0,arg=0;
    if (!number(p,star,id) || !id || p==star || *p++!=',') return false;
    const auto* name=p;
    while (p!=star && *p!=',') ++p;
    const auto length=static_cast<unsigned>(p-name);
    if (p==star) return false;
    ++p;
    if (!number(p,star,arg) || p!=star) return false;
    constexpr const char* names[]={"START","PAUSE","RESUME","STOP","TEMP","TIME","RH","HOLD","PROFILE","ROTATION"};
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
