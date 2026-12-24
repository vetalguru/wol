#include "wolsocket.h"

#include <arpa/inet.h>
#include <cerrno>
#include <net/if.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <system_error>
#include <unistd.h>

namespace {

ssize_t check(ssize_t result, const std::string& action) {
    if (result < 0) {
        throw std::system_error(errno, std::generic_category(), action);
    }
    return result;
}

} // namespace

Socket::Socket(int aDomain, int aType, int aProtocol)
    : m_fd(static_cast<int>(check(::socket(aDomain, aType, aProtocol), "cannot create a socket"))) {}

Socket::~Socket() {
    ::close(m_fd);
}

WolSocket::WolSocket(const std::optional<std::string>& interface)
    : m_socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0) {
    const int broadcast = 1;
    check(::setsockopt(m_socket.get(), SOL_SOCKET, SO_BROADCAST, &broadcast, sizeof(broadcast)),
          "cannot allow broadcasts");
    if (interface) {
        const std::string action = "cannot use the interface " + *interface;
        // The kernel would cut a long name short and take an empty one for "any interface".
        check(::if_nametoindex(interface->c_str()) == 0 ? -1 : 0, action);
        check(::setsockopt(m_socket.get(), SOL_SOCKET, SO_BINDTODEVICE, interface->c_str(),
                           static_cast<socklen_t>(interface->size())),
              action);
    }
}

void WolSocket::send(const std::vector<uint8_t>& packet, in_addr address, uint16_t port) const {
    sockaddr_in target{};
    target.sin_family = AF_INET;
    target.sin_port = htons(port);
    target.sin_addr = address;
    // A datagram is sent whole or not at all.
    check(::sendto(m_socket.get(), packet.data(), packet.size(), 0,
                   reinterpret_cast<const sockaddr*>(&target), sizeof(target)),
          "cannot send the packet");
}
