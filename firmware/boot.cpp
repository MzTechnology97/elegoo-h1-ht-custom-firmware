// Permanent first flash page. It completes a staged update, then starts the application.
// Updates never rewrite this page, so a power cut during installation resumes on the next start.
// Nothing here may use code or data outside this file: the application area can be blank.
#include "update_image.hpp"

extern "C" {
extern std::uint32_t _stack_top;
[[noreturn]] void Boot_Handler();
}

namespace {
using namespace h1::update;

constexpr std::uint32_t flashKey = 0x40022004;
constexpr std::uint32_t flashStatus = 0x4002200c;
constexpr std::uint32_t flashControl = 0x40022010;
constexpr std::uint32_t flashAddress = 0x40022014;

[[noreturn]] void reset() {
    word(0xe000ed0c) = 0x05fa0004;
    asm volatile("dsb" ::: "memory");
    for (;;) asm volatile("nop");
}

bool finishFlash() {
    while (word(flashStatus) & 1u) word(0x40003000) = 0xaaaa;
    const bool ok = !(word(flashStatus) & 0x14u);
    word(flashStatus) = 0x34;
    return ok;
}

bool programWord(std::uint32_t address, std::uint32_t value) {
    word(flashControl) = 1;
    word(address) = value;
    return finishFlash() && word(address) == value;
}

class ImageWriter {
public:
    void put(std::uint8_t value) {
        bytes()[position_ % pageBytes] = value;
        if (++position_ % pageBytes == 0) writePage(position_ - pageBytes);
    }

    std::uint8_t back(std::uint32_t distance) const {
        const auto address = position_ - distance;
        return address >= position_ / pageBytes * pageBytes ? bytes()[address % pageBytes] :
               *reinterpret_cast<const volatile std::uint8_t*>(address);
    }

    bool finish() {
        if (position_ % pageBytes) {
            const auto page = position_ / pageBytes * pageBytes;
            while (position_ % pageBytes) bytes()[position_++ % pageBytes] = 0xff;
            writePage(page);
        }
        return ok_;
    }

    std::uint32_t written() const { return position_ - application; }

private:
    std::uint8_t* bytes() { return reinterpret_cast<std::uint8_t*>(page_); }
    const std::uint8_t* bytes() const { return reinterpret_cast<const std::uint8_t*>(page_); }

    void writePage(std::uint32_t address) {
        word(flashControl) = 2;
        word(flashAddress) = address;
        word(flashControl) = 0x42;
        ok_ = finishFlash() && ok_;
        for (unsigned i = 0; i < pageBytes / 4; ++i) ok_ = programWord(address + i * 4, page_[i]) && ok_;
    }

    std::uint32_t page_[pageBytes / 4];
    std::uint32_t position_ = application;
    bool ok_ = true;
};

// LZ4 block format. Matches are copied from the pages already written, so no window is kept in SRAM.
bool unpack(ImageWriter& output) {
    auto source = staging + headerBytes;
    const auto end = source + header(packedBytesWord);
    const auto limit = header(imageBytesWord);
    const auto next = [&]() -> unsigned {
        return source < end ? *reinterpret_cast<const volatile std::uint8_t*>(source++) : 0u;
    };
    const auto length = [&](unsigned count) {
        if (count == 15) {
            unsigned more;
            do count += more = next(); while (more == 255);
        }
        return count;
    };
    while (source < end) {
        const auto token = next();
        auto count = length(token >> 4);
        if (count > end - source || count > limit - output.written()) return false;
        while (count--) output.put(static_cast<std::uint8_t>(next()));
        if (source >= end) break;
        auto distance = next();
        distance |= next() << 8;
        count = length(token & 15u) + 4;
        if (!distance || distance > output.written() || count > limit - output.written()) return false;
        while (count--) output.put(output.back(distance));
    }
    return output.written() == limit && output.finish();
}

// Returns false when the staged image is unusable and the application was not touched.
bool install() {
    if (!stagedImageValid()) {
        if (header(startedWord) == blank) return false;
        reset(); // The application is incomplete. The stock loader can still restore it from microSD.
    }
    word(0x40021018) = word(0x40021018) | (1u << 3); // Hold the heater output low.
    word(0x40010c14) = 1u << 1;
    word(0x40010c00) = (word(0x40010c00) & ~0xf0u) | 0x20u;
    word(0x40021000) = word(0x40021000) | 1u; // Flash programming uses IRC8M.
    while (!(word(0x40021000) & 2u)) {}

    word(flashKey) = 0x45670123;
    word(flashKey) = 0xcdef89ab;
    finishFlash();
    if (header(startedWord) == blank) programWord(staging + startedWord * 4u, 0);
    ImageWriter output;
    if (!unpack(output) || crc32(application, header(imageBytesWord)) != header(imageCrcWord)) reset();
    programWord(staging + doneWord * 4u, 0);
    word(flashControl) = 1u << 7;
    return true;
}
}

extern "C" [[gnu::used, noreturn]] void bootMain() {
    if (header(commitWord) == committed && header(doneWord) == blank) install();
    const auto stack = word(application);
    const auto entry = word(application + 4);
    if (entry - application >= applicationEnd - application) reset();
    asm volatile("msr msp, %0\nisb\nbx %1" :: "r"(stack), "r"(entry));
    __builtin_unreachable();
}

extern "C" [[gnu::naked]] void Boot_Handler() {
    asm volatile("cpsid i\nldr r0, =_stack_top\nmsr msp, r0\nb bootMain\n.ltorg\n");
}

asm(
    ".section .boot_vectors, \"a\", %progbits\n"
    ".word _stack_top, Boot_Handler\n"
    ".previous\n"
);
