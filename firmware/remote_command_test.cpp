#include "remote_command.hpp"
#include "uart_history.hpp"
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
    assert(unpackProgram(11u | (16u<<4), p) && p.temperature==100);
    assert(!unpackProgram(12u | (16u<<4), p));
    assert(parse(frame("9,STORAGE,25").c_str(),c) && c.verb==Verb::storage && c.arg==25);
    assert(!unpackProgram(4u | (1u<<4) | (20u<<12) | (1u<<19), p));
    assert(parse(frame("4,ROT_SPEED,75").c_str(),c) && c.verb==Verb::rotation_speed);
    assert(parse(frame("5,PROGRAM,123").c_str(),c) && c.verb==Verb::program);
    assert(parse(frame("6,DISPLAY,1").c_str(),c) && c.verb==Verb::display && c.arg==1);
    assert(parse(frame("7,UPDATE,190000").c_str(),c) && c.verb==Verb::update && c.arg==190000);
    assert(parse(frame("8,INSTALL,0").c_str(),c) && c.verb==Verb::install);

    const auto block = [](const char* body) { auto line=frame(body); line[0]='#'; return line; };
    const auto state = [](const char* body) { auto line=frame(body); line[0]='$'; return line; };
    Network n{};
    assert(parseNetwork(state("3232235777,61,1,Casa, 2").c_str(),n));
    assert(n.ip==0xc0a80101u && n.rssi==61 && n.homeAssistant==1 && !std::strcmp(n.name,"Casa, 2"));
    assert(parseNetwork(state("0,0,0,").c_str(),n) && !n.rssi && !*n.name);
    assert(!parseNetwork(state("1,61,2,x").c_str(),n) && !parseNetwork(state("1,61,1").c_str(),n));
    assert(!parseNetwork(state("1,61,1,123456789012345678901234567890123").c_str(),n));
    assert(!parseNetwork("$1,61,1,x*0000",n));
    Data d{};
    assert(parseData(block("192,AAEC/w==").c_str(),d) && d.offset==192 && d.length==4);
    assert(d.bytes[0]==0 && d.bytes[1]==1 && d.bytes[2]==2 && d.bytes[3]==255);
    const auto full = block(("4294967292,"+std::string(256,'/')).c_str());
    assert(full.size()==dataLineCapacity && parseData(full.c_str(),d) && d.length==192 && d.bytes[191]==255);
    for (auto bad : {"0,","0,AAEC","0,AAE=","2,AAEC/w==","0,AAEC/w=","0,AAEC/w==AAEC/w==","0,AA*C/w==","0,=AEC/w==",",AAEC/w=="})
        assert(!parseData(block(bad).c_str(),d));
    assert(!parseData(block(("0,"+std::string(260,'/')).c_str()).c_str(),d));
    auto flipped=block("192,AAEC/w=="); flipped[6]='B';
    assert(!parseData(flipped.c_str(),d) && !parseData(frame("192,AAEC/w==").c_str(),d));
    // A data line can outlive an OTA session; the history buffer must not
    // accept a line accumulated with the larger OTA bound.
    using namespace h1::cold::uart;
    char history[historyCapacity][messageCapacity + 1]{};
    std::memset(history[1], 'X', sizeof history[1]);
    const std::string maximum(messageCapacity, 'a');
    assert(copyHistoryLine(history[0], maximum.c_str(), static_cast<unsigned>(maximum.size())));
    assert(std::strcmp(history[0], maximum.c_str()) == 0);
    assert(!copyHistoryLine(history[0], full.c_str(), static_cast<unsigned>(full.size())));
    assert(!copyHistoryLine(history[0], full.c_str(), messageCapacity + 1));
    assert(!copyHistoryLine(history[0], "", 0));
    assert(std::strcmp(history[0], maximum.c_str()) == 0);
    for (char byte : history[1]) assert(byte == 'X');
    std::puts("Remote protocol CRC, strict command parsing, atomic program, update blocks and history bounds passed.");
}
