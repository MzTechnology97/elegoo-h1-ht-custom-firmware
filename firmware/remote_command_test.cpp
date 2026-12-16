#include "remote_command.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace h1::cold::remote;
static std::string frame(const char* body) {
    char suffix[8];
    std::snprintf(suffix,sizeof suffix,"*%04X",static_cast<unsigned>(crc(body,body+std::strlen(body))));
    return std::string("@")+body+suffix;
}
int main() {
    const char* known="123456789";
    assert(crc(known,known+9)==0x29b1);
    Command c{};
    assert(parse(frame("1,START,0").c_str(),c) && c.id==1 && c.verb==Verb::start);
    assert(parse(frame("4294967295,TEMP,85").c_str(),c) && c.arg==85);
    for (auto bad : {"0,STOP,0","4294967296,STOP,0","1,START,1","1,TEMP,-1","1,TEMP,4294967296","1,TEMP,65,0","1,HEAT,1","1,STOP,0 "})
        assert(!parse(frame(bad).c_str(),c));
    auto damaged=frame("1,TEMP,65"); damaged[damaged.find("65")]='8';
    assert(!parse(damaged.c_str(),c));
    assert(!parse("@1,START,0*0000",c));
    std::puts("Remote protocol CRC and strict command parsing passed.");
}
