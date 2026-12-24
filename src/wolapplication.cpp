#include "wolapplication.h"

#include <arpa/inet.h>
#include <array>
#include <cstdint>
#include <exception>
#include <getopt.h>
#include <netinet/in.h>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "magicpacket.h"
#include "wolsocket.h"

namespace {

constexpr const char* kHelp =
    R"(Usage: wol [OPTION]... MAC_ADDRESS...

Wake-on-LAN (WOL) utility to send wake-up signals to remote computers.

Options:
  -a, --address ADDRESS    IPv4 address to send to, usually the broadcast address
                           of a subnet (default: 255.255.255.255)
  -p, --port PORT          UDP port to send to (default: 9)
  -i, --interface NAME     network interface to send through
                           (default: the system chooses one)
  -s, --secureon PASSWORD  SecureOn password, 6 bytes written like a MAC address
  -h, --help               show this help and exit
  -V, --version            show the version and exit

Exit codes: 0 all packets are sent, 1 something is not sent, 2 wrong usage.
A sent packet does not mean that the computer woke up: Wake-on-LAN has no answer.

Examples:
  wol 00:1A:2B:3C:4D:5E
  wol 00-1A-2B-3C-4D-5E 00:1A:2B:3C:4D:5F
  wol -i eth1 00:1A:2B:3C:4D:5E
  wol -a 192.168.1.255 -p 7 00:1A:2B:3C:4D:5E
)";

class UsageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct Options {
    bool help = false;
    bool version = false;
    std::string address = "255.255.255.255";
    in_addr target{htonl(INADDR_BROADCAST)};
    uint16_t port = 9;
    std::optional<std::string> interface;
    std::optional<MacAddress> password;
    std::vector<MacAddress> macs;
};

MacAddress requireMac(const std::string& text, const std::string& what) {
    const auto mac = parseMac(text);
    if (!mac) {
        throw UsageError("wrong " + what + " '" + text + "', expected a form like 00:1A:2B:3C:4D:5E");
    }
    return *mac;
}

// getopt gives the letter of an option that it knows, also when the long name was used.
std::string currentOption(char** argv) {
    if (optopt == 0) {
        return argv[optind - 1];
    }
    return {'-', static_cast<char>(optopt)};
}

Options parseOptions(int argc, char** argv) {
    static constexpr std::array<option, 7> kLongOptions{{{"address", required_argument, nullptr, 'a'},
                                                         {"port", required_argument, nullptr, 'p'},
                                                         {"interface", required_argument, nullptr, 'i'},
                                                         {"secureon", required_argument, nullptr, 's'},
                                                         {"help", no_argument, nullptr, 'h'},
                                                         {"version", no_argument, nullptr, 'V'},
                                                         {nullptr, 0, nullptr, 0}}};
    Options options;
    optind = 0; // Start over, also after an earlier call.
    int letter = 0;
    while ((letter = ::getopt_long(argc, argv, ":a:p:i:s:hV", kLongOptions.data(), nullptr)) != -1) {
        switch (letter) {
        case 'a':
            options.address = optarg;
            if (::inet_pton(AF_INET, optarg, &options.target) != 1) {
                throw UsageError("wrong IPv4 address '" + options.address + "'");
            }
            break;
        case 'p':
            options.port = parseNumber<uint16_t>(optarg).value_or(0);
            if (options.port == 0) {
                throw UsageError("wrong port '" + std::string(optarg) + "', expected 1 to 65535");
            }
            break;
        case 'i':
            options.interface = optarg;
            break;
        case 's':
            options.password = requireMac(optarg, "SecureOn password");
            break;
        case 'h':
            options.help = true;
            return options;
        case 'V':
            options.version = true;
            return options;
        case ':':
            throw UsageError("option '" + currentOption(argv) + "' needs a value");
        default:
            throw UsageError("wrong option '" + currentOption(argv) + "'");
        }
    }
    for (int i = optind; i < argc; ++i) {
        options.macs.push_back(requireMac(argv[i], "MAC address"));
    }
    if (options.macs.empty()) {
        throw UsageError("no MAC address given");
    }
    return options;
}

} // namespace

int WolApplication::run(int argc, char** argv) const {
    try {
        const Options options = parseOptions(argc, argv);
        if (options.help) {
            m_out << kHelp;
            return kExitOk;
        }
        if (options.version) {
            m_out << "wol " << WOL_VERSION << '\n';
            return kExitOk;
        }

        std::string target = options.address + ':' + std::to_string(options.port);
        if (options.interface) {
            target += " through " + *options.interface;
        }
        const WolSocket socket(options.interface);
        for (const MacAddress& mac : options.macs) {
            socket.send(makeMagicPacket(mac, options.password), options.target, options.port);
            m_out << "Sent a magic packet for " << toString(mac) << " to " << target << '\n';
        }
        return kExitOk;
    } catch (const UsageError& error) {
        m_err << "wol: " << error.what() << "\nTry 'wol --help' for more information.\n";
        return kExitUsage;
    } catch (const std::exception& error) {
        m_err << "wol: " << error.what() << '\n';
        return kExitSendFailed;
    }
}
