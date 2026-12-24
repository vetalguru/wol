#include "wolapplication.h"

#include <cstdint>
#include <gtest/gtest.h>
#include <sstream>
#include <string>
#include <vector>

#include "magicpacket.h"
#include "receiver.h"

namespace {

constexpr MacAddress kMac{0x00, 0x1A, 0x2B, 0x3C, 0x4D, 0x5E};
constexpr MacAddress kOtherMac{0x02, 0x00, 0x00, 0x00, 0x00, 0x01};
const std::string kMacText = "00:1A:2B:3C:4D:5E";

struct Result {
    int code;
    std::string out;
    std::string err;
};

Result run(std::vector<std::string> arguments) {
    arguments.insert(arguments.begin(), "wol");
    std::vector<char*> argv;
    argv.reserve(arguments.size() + 1);
    // cppcheck-suppress constVariableReference ; argv is not const
    for (std::string& argument : arguments) {
        argv.push_back(argument.data());
    }
    argv.push_back(nullptr);
    std::ostringstream out;
    std::ostringstream err;
    const int code = WolApplication(out, err).run(static_cast<int>(arguments.size()), argv.data());
    return {code, out.str(), err.str()};
}

void expectUsageError(const std::vector<std::string>& arguments, const std::string& message) {
    const Result result = run(arguments);
    EXPECT_EQ(result.code, WolApplication::kExitUsage) << message;
    EXPECT_EQ(result.out, "");
    EXPECT_EQ(result.err, "wol: " + message + "\nTry 'wol --help' for more information.\n");
}

TEST(WolApplication, SendsAPacketForEveryAddress) {
    const Receiver receiver;
    const std::string port = std::to_string(receiver.port());
    const Result result = run({"-a", "127.255.255.255", "-p", port, kMacText, "02-00-00-00-00-01"});
    EXPECT_EQ(result.code, WolApplication::kExitOk);
    EXPECT_EQ(result.err, "");
    EXPECT_EQ(result.out, "Sent a magic packet for 00:1a:2b:3c:4d:5e to 127.255.255.255:" + port +
                              "\nSent a magic packet for 02:00:00:00:00:01 to 127.255.255.255:" + port +
                              "\n");
    EXPECT_EQ(receiver.receive(), makeMagicPacket(kMac));
    EXPECT_EQ(receiver.receive(), makeMagicPacket(kOtherMac));
    EXPECT_TRUE(receiver.isEmpty());
}

TEST(WolApplication, TakesLongOptionsAfterTheAddress) {
    const Receiver receiver;
    const std::string port = std::to_string(receiver.port());
    const Result result = run(
        {kMacText, "--address=127.0.0.1", "--port", port, "--interface=lo", "--secureon=02:00:00:00:00:01"});
    EXPECT_EQ(result.code, WolApplication::kExitOk);
    EXPECT_EQ(result.out, "Sent a magic packet for 00:1a:2b:3c:4d:5e to 127.0.0.1:" + port + " through lo\n");
    EXPECT_EQ(receiver.receive(), makeMagicPacket(kMac, kOtherMac));
}

TEST(WolApplication, SendsNothingWhenOneAddressIsWrong) {
    const Receiver receiver;
    expectUsageError({"-a", "127.0.0.1", "-p", std::to_string(receiver.port()), kMacText, "nonsense"},
                     "wrong MAC address 'nonsense', expected a form like 00:1A:2B:3C:4D:5E");
    EXPECT_TRUE(receiver.isEmpty());
}

TEST(WolApplication, ExplainsWrongUsage) {
    expectUsageError({}, "no MAC address given");
    expectUsageError({"-a", "192.168.1", kMacText}, "wrong IPv4 address '192.168.1'");
    for (const std::string port : {"0", "65536", "-1", "wol"}) {
        expectUsageError({"-p", port, kMacText}, "wrong port '" + port + "', expected 1 to 65535");
    }
    expectUsageError({"-s", "secret", kMacText},
                     "wrong SecureOn password 'secret', expected a form like 00:1A:2B:3C:4D:5E");
    expectUsageError({"-x", kMacText}, "wrong option '-x'");
    expectUsageError({"--wrong", kMacText}, "wrong option '--wrong'");
    expectUsageError({kMacText, "-p"}, "option '-p' needs a value");
    expectUsageError({kMacText, "--port"}, "option '-p' needs a value");
}

TEST(WolApplication, SaysWhyItCannotSend) {
    const Result result = run({"-i", "no-such-if", kMacText});
    EXPECT_EQ(result.code, WolApplication::kExitSendFailed);
    EXPECT_EQ(result.out, "");
    EXPECT_EQ(result.err, "wol: cannot use the interface no-such-if: No such device\n");
}

TEST(WolApplication, ShowsHelpAndVersion) {
    for (const char* option : {"-h", "--help"}) {
        const Result help = run({option});
        EXPECT_EQ(help.code, WolApplication::kExitOk);
        EXPECT_EQ(help.err, "");
        EXPECT_EQ(help.out.rfind("Usage: wol [OPTION]... MAC_ADDRESS...\n", 0), 0U) << help.out;
    }
    for (const char* option : {"-V", "--version"}) {
        const Result version = run({option});
        EXPECT_EQ(version.code, WolApplication::kExitOk);
        EXPECT_EQ(version.out, "wol " WOL_VERSION "\n");
    }
}

} // namespace
