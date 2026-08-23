#pragma once

#include <cstdint>
#include <string>

namespace echidna {

class NetworkClient;

class UdpReporter {
public:
    explicit UdpReporter(NetworkClient& client);
    void sendReport(const std::string& flag, const std::string& dll,
                     const std::string& player, uint32_t pid) const;
    void sendHeartbeat(const std::string& player, uint32_t tick) const;

private:
    NetworkClient& client_;
};

} // namespace echidna