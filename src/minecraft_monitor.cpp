#include "echidna/minecraft_monitor.h"

#include <chrono>
#include <iostream>
#include <thread>
#include <utility>

#include "echidna/config.h"
#include "echidna/detections/ea001.h"
#include "echidna/packets.h"
#include "echidna/xbox_identity.h"

namespace echidna {

MinecraftMonitor::MinecraftMonitor(const MinecraftProcess& process,
                                   NetworkClient& networkClient,
                                   std::string player,
                                   std::string hwid,
                                   std::string osInfo)
    : process_(process),
      networkClient_(networkClient),
      player_(std::move(player)),
      hwid_(std::move(hwid)),
      osInfo_(std::move(osInfo)) {}

MinecraftMonitor::~MinecraftMonitor() {
    if (inSession_.load()) {
        endSession(DisconnectReason::ClientStop);
    }
    if (processHandle_ && processHandle_ != INVALID_HANDLE_VALUE) {
        CloseHandle(processHandle_);
        processHandle_ = nullptr;
    }
}

void MinecraftMonitor::stop() {
    shouldStop_.store(true);
    cv_.notify_all();
}

bool MinecraftMonitor::sleepInterruptible(unsigned int milliseconds) {
    std::unique_lock<std::mutex> lock(cvMutex_);
    return !cv_.wait_for(lock, std::chrono::milliseconds(milliseconds), [this] {
        return shouldStop_.load();
    });
}

void MinecraftMonitor::startSession() {
    if (inSession_.load()) {
        return;
    }

    inSession_.store(true);
    consecutiveInactiveCycles_ = 0;
    heartbeatTicks_ = 0;

    std::cout << "\n[Echidna] Server connection detected! Starting session for: " << player_ << "\n";

    EchidnaPacket creationPkt = EchidnaPacket::createClientCreation(
        player_,
        kClientVersion,
        osInfo_,
        processId_,
        getCurrentTimestampMs(),
        hwid_);
    networkClient_.sendPacket(creationPkt);
}

void MinecraftMonitor::endSession(DisconnectReason reason) {
    if (!inSession_.load()) {
        return;
    }

    inSession_.store(false);
    consecutiveInactiveCycles_ = 0;

    std::cout << "\n[Echidna] Disconnected from server. Ending session...\n";

    EchidnaPacket discPkt = EchidnaPacket::createDisconnect(
        reason,
        player_,
        getCurrentTimestampMs());
    networkClient_.sendPacket(discPkt);

    reportedDlls_.clear();
    std::cout << "[Echidna] Waiting for next server connection...\n";
}

void MinecraftMonitor::handleServerPacket(const EchidnaPacket& packet) {
    if (packet.type == PacketType::Disconnect) {
        std::cout << "\n[Echidna][Server] Kill signal received from server!\n"
                  << "  Reason: " << static_cast<uint32_t>(packet.disconnect.reason)
                  << " (" << disconnectReasonToString(packet.disconnect.reason) << ")\n";

        if (processId_ != 0) {
            std::cout << "[Echidna] Terminating Minecraft process upon server command...\n";
            process_.killProcess(processId_);
        }

        endSession(DisconnectReason::ServerTerminate);
        stop();
    } else if (packet.type == PacketType::Heartbeat || packet.type == PacketType::ClientCreation) {
        if (!inSession_.load()) {
            startSession();
        }
    }
}

void MinecraftMonitor::run() {
    networkClient_.startReceiver([this](const EchidnaPacket& pkt) {
        this->handleServerPacket(pkt);
    });

    std::cout << "[Echidna] Waiting for " << kMinecraftExecutable << "...\n";

    while (!shouldStop_.load()) {
        processId_ = MinecraftProcess::findProcessId();
        if (processId_ != 0) {
            break;
        }
        if (!sleepInterruptible(1000)) {
            return;
        }
    }

    if (shouldStop_.load()) {
        return;
    }

    std::cout << "[Echidna] Minecraft instance detected (PID: " << processId_ << ")\n";
    processHandle_ = MinecraftProcess::openProcess(processId_);

    std::cout << "[Echidna] Waiting for game initialization (" << kInitialLoadWaitSec << "s)...\n";
    if (!sleepInterruptible(kInitialLoadWaitSec * 1000)) {
        return;
    }

    std::vector<ModuleInfo> initialModules = MinecraftProcess::getLoadedModules(processId_);
    for (const auto& mod : initialModules) {
        baseDlls_.insert(mod.path);
    }
    std::cout << "[Echidna] Base modules registered: " << baseDlls_.size() << "\n";
    std::cout << "[Echidna] Monitoring active. Waiting for Minecraft to join a server...\n";

    while (!shouldStop_.load()) {
        if (!MinecraftProcess::isProcessRunning(processHandle_)) {
            std::cout << "[Echidna] Minecraft closed.\n";
            endSession(DisconnectReason::GameExit);
            break;
        }

        bool activeConnection = MinecraftProcess::hasActiveServerConnection(processId_);

        if (activeConnection) {
            consecutiveInactiveCycles_ = 0;
            if (!inSession_.load()) {
                startSession();
            }
        } else {
            if (inSession_.load()) {
                ++consecutiveInactiveCycles_;
                if (consecutiveInactiveCycles_ >= 3) {
                    endSession(DisconnectReason::ClientStop);
                }
            }
        }

        if (inSession_.load()) {
            checkXboxAccountSwitch();

            ++heartbeatTicks_;
            if (heartbeatTicks_ >= static_cast<unsigned int>(kHeartbeatIntervalTicks)) {
                EchidnaPacket hbPkt = EchidnaPacket::createHeartbeat(
                    player_, getCurrentTimestampMs(), heartbeatTicks_);
                networkClient_.sendPacket(hbPkt);
                heartbeatTicks_ = 0;
            }

            reportNewDlls(MinecraftProcess::getLoadedModules(processId_));
        }

        if (!sleepInterruptible(kCheckIntervalMs)) {
            break;
        }
    }

    if (processHandle_ && processHandle_ != INVALID_HANDLE_VALUE) {
        CloseHandle(processHandle_);
        processHandle_ = nullptr;
    }

    std::cout << "[Echidna] Monitor stopped.\n";
}

void MinecraftMonitor::checkXboxAccountSwitch() {
    std::string currentXboxUser = getXboxUsername();
    if (currentXboxUser != "Unknown" && currentXboxUser != "Desconocido" && currentXboxUser != player_) {
        std::cout << "\n[Echidna] Xbox Account Switch:\n"
                  << "  Old account: " << player_ << "\n"
                  << "  New account: " << currentXboxUser << "\n";

        EchidnaPacket switchPacket = EchidnaPacket::createXboxSwitch(
            player_, currentXboxUser, getCurrentTimestampMs());
        networkClient_.sendPacket(switchPacket);

        player_ = std::move(currentXboxUser);
    }
}

void MinecraftMonitor::reportNewDlls(const std::vector<ModuleInfo>& currentModules) {
    const auto flags = EA001Detection::detect(
        baseDlls_,
        currentModules,
        reportedDlls_,
        player_,
        processId_,
        getCurrentTimestampMs());

    for (const auto& flag : flags) {
        networkClient_.sendPacket(flag);
    }
}

} // namespace echidna