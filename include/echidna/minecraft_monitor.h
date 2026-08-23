#pragma once

#include <set>
#include <string>

#include "echidna/minecraft_process.h"
#include "echidna/udp_reporter.h"

namespace echidna {

class MinecraftMonitor {
public:
    MinecraftMonitor(const MinecraftProcess& process, const UdpReporter& reporter,
                     std::string player);
    void run();

private:
    void reportNewDlls(const std::set<std::string>& currentDlls);

    const MinecraftProcess& process_;
    const UdpReporter& reporter_;
    std::string player_;
    unsigned int heartbeatTicks_ = 0;
    DWORD processId_ = 0;
    std::set<std::string> baseDlls_;
    std::set<std::string> reportedDlls_;
};

}