#ifndef WOLSOCKET_H
#define WOLSOCKET_H

#include <cstdint>
#include <netinet/in.h>
#include <optional>
#include <string>
#include <vector>

// Owns a file descriptor of a socket.
class Socket {
public:
    Socket(int aDomain, int aType, int aProtocol);
    ~Socket();

    Socket(const Socket&) = delete;
    Socket(Socket&&) = delete;
    Socket& operator=(const Socket&) = delete;
    Socket& operator=(Socket&&) = delete;

    [[nodiscard]] int get() const { return m_fd; }

private:
    int m_fd;
};

// A UDP socket that may send broadcasts. Every failure is a std::system_error with the reason.
class WolSocket {
public:
    // With an interface, packets leave through it whatever the routes say.
    explicit WolSocket(const std::optional<std::string>& interface);

    void send(const std::vector<uint8_t>& packet, in_addr address, uint16_t port) const;

private:
    Socket m_socket;
};

#endif // WOLSOCKET_H
