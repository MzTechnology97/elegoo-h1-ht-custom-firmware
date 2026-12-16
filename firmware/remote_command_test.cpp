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
    Program p{};
    assert(unpackProgram(4u | (16u<<4) | (20u<<12) | (2u<<19), p));
    assert(p.temperature==65 && p.minutes==480 && p.humidity==20 && p.hold==60);
    assert(!unpackProgram(1u<<27, p));
    assert(!unpackProgram(9u | (16u<<4), p));
    assert(!unpackProgram(4u | (1u<<4) | (20u<<12) | (1u<<19), p));
    assert(parse(frame("4,ROT_SPEED,75").c_str(),c) && c.verb==Verb::rotation_speed);
    assert(parse(frame("5,PROGRAM,123").c_str(),c) && c.verb==Verb::program);
    assert(parse(frame("6,DISPLAY,1").c_str(),c) && c.verb==Verb::display && c.arg==1);
    std::puts("Remote protocol CRC, strict command parsing and atomic program passed.");
}
