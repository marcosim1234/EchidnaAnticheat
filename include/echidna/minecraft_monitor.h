#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <windows.h>

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "echidna/minecraft_process.h"
#include "echidna/network_client.h"

namespace echidna {

class MinecraftMonitor {
public:
    MinecraftMonitor(const MinecraftProcess& process,
                     NetworkClient& networkClient,
                     std::string player,
                     std::string hwid,
                     std::string osInfo);
    ~MinecraftMonitor();

    void run();
    void stop();
    bool isInSession() const { return inSession_.load(); }

private:
    void reportNewDlls(const std::vector<ModuleInfo>& currentModules);
    void checkXboxAccountSwitch();
    void handleServerPacket(const EchidnaPacket& packet);
    void startSession();
    void endSession(DisconnectReason reason);
    bool sleepInterruptible(unsigned int milliseconds);

    const MinecraftProcess& process_;
    NetworkClient& networkClient_;
    std::string player_;
    std::string hwid_;
    std::string osInfo_;
    std::atomic<bool> shouldStop_{false};
    std::atomic<bool> inSession_{false};
    std::condition_variable cv_;
    std::mutex cvMutex_;
    unsigned int heartbeatTicks_ = 0;
    unsigned int consecutiveInactiveCycles_ = 0;
    DWORD processId_ = 0;
    HANDLE processHandle_ = nullptr;
    std::set<std::string> baseDlls_;
    std::set<std::string> reportedDlls_;
};

} // namespace echidna