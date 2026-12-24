#ifndef WOLAPPLICATION_H
#define WOLAPPLICATION_H

#include <iosfwd>

class WolApplication {
public:
    static constexpr int kExitOk = 0;
    static constexpr int kExitSendFailed = 1;
    static constexpr int kExitUsage = 2;

    WolApplication(std::ostream& out, std::ostream& err) : m_out(out), m_err(err) {}

    // Returns the exit code of the program. The order of argv may change: options move to the front.
    int run(int argc, char** argv) const;

private:
    std::ostream& m_out;
    std::ostream& m_err;
};

#endif // WOLAPPLICATION_H
