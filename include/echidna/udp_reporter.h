#pragma once

#include <string>

namespace echidna {

class UdpReporter {
public:
    void sendReport(const std::string& flag, const std::string& dll,
                     const std::string& player) const;
    void sendHeartbeat(const std::string& player) const;

private:
    void send(const std::string& message) const;
};

}