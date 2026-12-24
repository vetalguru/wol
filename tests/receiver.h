#ifndef RECEIVER_H
#define RECEIVER_H

#include <arpa/inet.h>
#include <array>
#include <cstdint>
#include <gtest/gtest.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <vector>

#include "wolsocket.h"

// Listens for UDP on a free port of all addresses, the loopback broadcast 127.255.255.255 included.
class Receiver {
public:
    Receiver() {
        const timeval timeout{5, 0};
        EXPECT_EQ(::setsockopt(m_socket.get(), SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)), 0);
        sockaddr_in address{};
        address.sin_family = AF_INET;
        socklen_t length = sizeof(address);
        EXPECT_EQ(::bind(m_socket.get(), reinterpret_cast<const sockaddr*>(&address), length), 0);
        EXPECT_EQ(::getsockname(m_socket.get(), reinterpret_cast<sockaddr*>(&address), &length), 0);
        m_port = ntohs(address.sin_port);
    }

    [[nodiscard]] uint16_t port() const { return m_port; }

    // The next datagram, or nothing after five seconds.
    [[nodiscard]] std::vector<uint8_t> receive() const {
        std::array<uint8_t, 2048> buffer{};
        const ssize_t length = ::recv(m_socket.get(), buffer.data(), buffer.size(), 0);
        return {buffer.begin(), buffer.begin() + (length > 0 ? length : 0)};
    }

    [[nodiscard]] bool isEmpty() const {
        uint8_t byte = 0;
        return ::recv(m_socket.get(), &byte, 1, MSG_DONTWAIT) < 0;
    }

private:
    Socket m_socket{AF_INET, SOCK_DGRAM, 0};
    uint16_t m_port = 0;
};

#endif // RECEIVER_H
