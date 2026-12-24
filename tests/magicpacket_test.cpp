#include "magicpacket.h"

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace {

constexpr MacAddress kMac{0x00, 0x1A, 0x2B, 0x3C, 0x4D, 0x5E};
constexpr MacAddress kPassword{0xDE, 0xAD, 0xBE, 0xEF, 0x00, 0x01};

TEST(ParseMac, AcceptsBothDelimitersAndAnyCase) {
    EXPECT_EQ(parseMac("00:1A:2B:3C:4D:5E"), kMac);
    EXPECT_EQ(parseMac("00-1A-2B-3C-4D-5E"), kMac);
    EXPECT_EQ(parseMac("00:1a:2b:3c:4d:5e"), kMac);
    EXPECT_EQ(parseMac("FF:ff:Ff:fF:00:09"), (MacAddress{0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x09}));
}

TEST(ParseMac, RejectsEverythingElse) {
    const std::vector<std::string> wrong{
        "",
        "00:1A:2B:3C:4D",
        "00:1A:2B:3C:4D:5",
        "00:1A:2B:3C:4D:5E:",
        "00:1A:2B:3C:4D:5E:6F",
        "001A2B3C4D5E",
        "00.1A.2B.3C.4D.5E",
        "00:1A-2B:3C-4D:5E", // mixed delimiters
        "00:1A:2B:3C:4D-5E",
        "0G:1A:2B:3C:4D:5E",
        "00:1A:2B:3C:4D:5G",
        "+0:1A:2B:3C:4D:5E",
        "-1:1A:2B:3C:4D:5E",
        " 0:1A:2B:3C:4D:5E",
        "0x:1A:2B:3C:4D:5E",
        "00:1A:2B:3C:4D:\xD0\xB0", // a Cyrillic letter
    };
    for (const std::string& text : wrong) {
        EXPECT_FALSE(parseMac(text)) << text;
    }
}

TEST(ToString, WritesWhatParseMacReads) {
    EXPECT_EQ(toString(kMac), "00:1a:2b:3c:4d:5e");
    EXPECT_EQ(parseMac(toString(kPassword)), kPassword);
}

TEST(ParseNumber, TakesOnlyWholeNumbersThatFit) {
    EXPECT_EQ(parseNumber<uint16_t>("0"), 0);
    EXPECT_EQ(parseNumber<uint16_t>("65535"), 65535);
    for (const char* text : {"", "65536", "-1", "+1", "9x", " 9", "0x9"}) {
        EXPECT_FALSE(parseNumber<uint16_t>(text)) << text;
    }
}

TEST(MagicPacket, IsSixFfAndSixteenAddresses) {
    const auto packet = makeMagicPacket(kMac);
    ASSERT_EQ(packet.size(), 102U);
    for (size_t i = 0; i < 6; ++i) {
        EXPECT_EQ(packet[i], 0xFF) << i;
    }
    for (size_t i = 6; i < packet.size(); ++i) {
        EXPECT_EQ(packet[i], kMac[i % 6]) << i;
    }
}

TEST(MagicPacket, EndsWithThePassword) {
    auto expected = makeMagicPacket(kMac);
    expected.insert(expected.end(), kPassword.begin(), kPassword.end());
    EXPECT_EQ(expected.size(), 108U);
    EXPECT_EQ(makeMagicPacket(kMac, kPassword), expected);
}

} // namespace
