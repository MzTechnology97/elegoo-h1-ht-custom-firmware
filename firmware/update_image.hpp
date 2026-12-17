#pragma once

#include <cstdint>

// A staged update in the unused upper flash, shared by the application and the boot block.
// package.py writes the same layout. Functions are static so boot.o keeps its own copies.
namespace h1::update {

inline constexpr std::uint32_t pageBytes = 2048;
inline constexpr std::uint32_t application = 0x08008800;
inline constexpr std::uint32_t applicationEnd = 0x08047000;
inline constexpr std::uint32_t staging = 0x08048000;
inline constexpr std::uint32_t stagingEnd = 0x08080000;

// Header words. The file leaves the last three blank; each is programmed once, in this order.
enum HeaderWord : unsigned {
    magicWord, packedBytesWord, packedCrcWord, imageBytesWord, imageCrcWord, buildWord, headerCrcWord,
    commitWord, startedWord, doneWord, headerWords
};
inline constexpr std::uint32_t headerBytes = headerWords * 4;
inline constexpr std::uint32_t magic = 0x31563148;   // "H1V1": SPA001-MB V1.2, format 1.
inline constexpr std::uint32_t committed = 0x54494d43;
inline constexpr std::uint32_t blank = 0xffffffff;

static inline volatile std::uint32_t& word(std::uint32_t address) {
    return *reinterpret_cast<volatile std::uint32_t*>(address);
}

static inline std::uint32_t header(HeaderWord index) {
    return word(staging + index * 4u);
}

static inline std::uint32_t crc32(std::uint32_t address, std::uint32_t bytes) {
    std::uint32_t crc = 0xffffffff;
    for (std::uint32_t i = 0; i < bytes; ++i) {
        if (i % 1024 == 0) word(0x40003000) = 0xaaaa; // Reload the watchdog; this never starts it.
        crc ^= *reinterpret_cast<const volatile std::uint8_t*>(address + i);
        for (unsigned bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
    }
    return ~crc;
}

static inline bool stagedImageValid() {
    return header(magicWord) == magic && crc32(staging, headerCrcWord * 4u) == header(headerCrcWord) &&
           header(packedBytesWord) <= stagingEnd - staging - headerBytes &&
           header(imageBytesWord) >= 8 && header(imageBytesWord) <= applicationEnd - application &&
           crc32(staging + headerBytes, header(packedBytesWord)) == header(packedCrcWord);
}

}  // namespace h1::update
