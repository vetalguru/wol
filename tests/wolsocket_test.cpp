#include "wolsocket.h"

#include <cerrno>
#include <cstdint>
#include <gtest/gtest.h>
#include <netinet/in.h>
#include <optional>
#include <string>
#include <sys/socket.h>
#include <system_error>
#include <vector>

#include "receiver.h"

namespace {

const std::vector<uint8_t> kPacket{1, 2, 3};

template <typename Action>
std::error_code errorOf(Action action) {
    try {
        action();
    } catch (const std::system_error& error) {
        return error.code();
    }
    return {};
}

std::error_code errnoCode(int code) {
    return {code, std::generic_category()};
}

TEST(WolSocket, SendsBroadcasts) {
    const Receiver receiver;
    const in_addr loopbackBroadcast{htonl(0x7FFFFFFF)};
    WolSocket(std::nullopt).send(kPacket, loopbackBroadcast, receiver.port());
    EXPECT_EQ(receiver.receive(), kPacket);
}

TEST(WolSocket, SaysWhyItCannotSend) {
    const WolSocket socket(std::nullopt);
    const in_addr loopback{htonl(INADDR_LOOPBACK)};
    EXPECT_EQ(errorOf([&] { socket.send(kPacket, loopback, 0); }), errnoCode(EINVAL));
}

TEST(WolSocket, NeedsAnExistingInterface) {
    for (const std::string name : {"", "no-such-if", "a-name-that-is-too-long-for-the-kernel"}) {
        EXPECT_EQ(errorOf([&] { const WolSocket socket(name); }), errnoCode(ENODEV)) << name;
    }
}

TEST(Socket, SaysWhyItCannotOpen) {
    EXPECT_EQ(errorOf([] { const Socket socket(-1, SOCK_DGRAM, 0); }), errnoCode(EAFNOSUPPORT));
}

} // namespace
