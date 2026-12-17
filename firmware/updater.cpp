#include "updater.hpp"
#include "remote_command.hpp"
#include "storage.hpp"
#include "update_image.hpp"

namespace h1::cold::updater {
namespace {
constexpr std::uint32_t timeoutMs = 10000;

std::uint32_t total;
std::uint32_t received;
std::uint32_t lastDataAt;
bool receiving;
bool restartDue;
bool replyDue;
Status reply;

void answer(Status status) {
    reply = status;
    replyDue = true;
}

// A repeated block is safe: its page is erased again, or its words already match.
bool store(std::uint32_t offset, const std::uint8_t* bytes, unsigned length) {
    for (unsigned i = 0; i < length; i += 4) {
        const auto address = update::staging + offset + i;
        const auto value = static_cast<std::uint32_t>(bytes[i]) | static_cast<std::uint32_t>(bytes[i + 1]) << 8 |
                           static_cast<std::uint32_t>(bytes[i + 2]) << 16 | static_cast<std::uint32_t>(bytes[i + 3]) << 24;
        if (address % update::pageBytes == 0 && !journalFlash::erasePage(address)) return false;
        if (update::word(address) != value && !journalFlash::programWord(address, value)) return false;
    }
    return true;
}
}

bool begin(std::uint32_t bytes, std::uint32_t now) {
    if (bytes <= update::headerBytes || bytes > update::stagingEnd - update::staging || bytes % 4) return false;
    total = bytes;
    received = 0;
    lastDataAt = now;
    receiving = true;
    restartDue = false;
    answer(Status::receiving);
    return true;
}

void receive(const char* line, std::uint32_t now) {
    remote::Data data{};
    if (!receiving || !remote::parseData(line, data)) return;
    lastDataAt = now;
    // The reply always names the next wanted offset, so a lost or repeated line corrects itself.
    if (data.offset == received && data.length <= total - received) {
        if (!store(data.offset, data.bytes, data.length)) return;
        received += data.length;
    }
    answer(Status::receiving);
}

bool commit() {
    if (!receiving) return false;
    receiving = false;
    const bool valid = received == total && update::stagedImageValid() &&
                       update::header(update::packedBytesWord) + update::headerBytes <= total &&
                       journalFlash::programWord(update::staging + update::commitWord * 4u, update::committed);
    restartDue = valid;
    answer(valid ? Status::installing : Status::rejected);
    return valid;
}

void cancel() {
    receiving = false;
}

bool expired(std::uint32_t now) { return receiving && now - lastDataAt >= timeoutMs; }
bool active() { return receiving; }
bool installing() { return restartDue; }
bool replyPending() { return replyDue; }

bool takeReply(Status& status, std::uint32_t& nextOffset) {
    if (!replyDue) return false;
    replyDue = false;
    status = reply;
    nextOffset = received;
    return true;
}

}  // namespace h1::cold::updater
