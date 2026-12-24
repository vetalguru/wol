#include "magicpacket.h"

#include <cstddef>

namespace {

constexpr size_t kMacStrLength = 17;
constexpr size_t kSyncLength = 6;
constexpr size_t kMacRepeats = 16;

} // namespace

std::optional<MacAddress> parseMac(std::string_view text) {
    if (text.size() != kMacStrLength) {
        return std::nullopt;
    }
    const char delimiter = text[2];
    if (delimiter != ':' && delimiter != '-') {
        return std::nullopt;
    }

    MacAddress mac{};
    for (size_t i = 0; i < mac.size(); ++i) {
        const size_t start = i * 3;
        const auto byte = parseNumber<uint8_t>(text.substr(start, 2), 16);
        if (!byte || (i > 0 && text[start - 1] != delimiter)) {
            return std::nullopt;
        }
        mac[i] = *byte;
    }
    return mac;
}

std::string toString(const MacAddress& mac) {
    constexpr std::string_view kDigits = "0123456789abcdef";
    std::string text;
    for (const uint8_t byte : mac) {
        if (!text.empty()) {
            text += ':';
        }
        text += kDigits[byte >> 4U];
        text += kDigits[byte & 0x0FU];
    }
    return text;
}

std::vector<uint8_t> makeMagicPacket(const MacAddress& mac, const std::optional<MacAddress>& password) {
    std::vector<uint8_t> packet(kSyncLength, 0xFF);
    for (size_t i = 0; i < kMacRepeats; ++i) {
        packet.insert(packet.end(), mac.begin(), mac.end());
    }
    if (password) {
        packet.insert(packet.end(), password->begin(), password->end());
    }
    return packet;
}
