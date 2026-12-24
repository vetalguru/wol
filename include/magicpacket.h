#ifndef MAGICPACKET_H
#define MAGICPACKET_H

#include <array>
#include <charconv>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

using MacAddress = std::array<uint8_t, 6>;

// The whole text must be a number that fits the type.
template <typename Number>
std::optional<Number> parseNumber(std::string_view text, int base = 10) {
    Number number{};
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, number, base);
    if (result.ec != std::errc{} || result.ptr != end) {
        return std::nullopt;
    }
    return number;
}

// 00:1A:2B:3C:4D:5E or 00-1A-2B-3C-4D-5E, in any case.
std::optional<MacAddress> parseMac(std::string_view text);
std::string toString(const MacAddress& mac);

// 6 bytes of 0xFF, the address 16 times and, if there is one, the SecureOn password.
std::vector<uint8_t> makeMagicPacket(const MacAddress& mac,
                                     const std::optional<MacAddress>& password = std::nullopt);

#endif // MAGICPACKET_H
