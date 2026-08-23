#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <windows.h>

#include <atomic>
#include <set>
#include <string>

#include "echidna/minecraft_process.h"
#include "echidna/network_client.h"

namespace echidna {

class MinecraftMonitor {
public:
    MinecraftMonitor(const MinecraftProcess& process, NetworkClient& networkClient,
                     std::string player);
    ~MinecraftMonitor();

    void run();
    void stop();

private:
    void reportNewDlls(const std::set<std::string>& currentDlls);
    void checkXboxAccountSwitch();
    void handleServerPacket(const EchidnaPacket& packet);

    const MinecraftProcess& process_;
    NetworkClient& networkClient_;
    std::string player_;
    std::atomic<bool> shouldStop_{false};
    unsigned int heartbeatTicks_ = 0;
    DWORD processId_ = 0;
    HANDLE processHandle_ = nullptr;
    std::set<std::string> baseDlls_;
    std::set<std::string> reportedDlls_;
};

} // namespace echidna