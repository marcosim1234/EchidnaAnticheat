#include "echidna/minecraft_monitor.h"

#include <chrono>
#include <iostream>
#include <thread>
#include <utility>

#include "echidna/config.h"
#include "echidna/packets.h"
#include "echidna/xbox_identity.h"

namespace echidna {

MinecraftMonitor::MinecraftMonitor(const MinecraftProcess& process,
                                   NetworkClient& networkClient,
                                   std::string player)
    : process_(process),
      networkClient_(networkClient),
      player_(std::move(player)) {}

MinecraftMonitor::~MinecraftMonitor() {
    if (processHandle_ && processHandle_ != INVALID_HANDLE_VALUE) {
        CloseHandle(processHandle_);
        processHandle_ = nullptr;
    }
}

void MinecraftMonitor::stop() {
    shouldStop_.store(true);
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

        shouldStop_.store(true);
    }
}

void MinecraftMonitor::run() {
    networkClient_.startReceiver([this](const EchidnaPacket& pkt) {
        this->handleServerPacket(pkt);
    });

    std::cout << "[Echidna] Waiting for " << kMinecraftExecutable << "...\n";

    while (processId_ == 0 && !shouldStop_.load()) {
        processId_ = MinecraftProcess::findProcessId();
        if (processId_ == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        }
    }

    if (shouldStop_.load()) {
        return;
    }

    std::cout << "[Echidna] Minecraft instance detected (PID: " << processId_ << ")\n";
    processHandle_ = MinecraftProcess::openProcess(processId_);

    std::cout << "[Echidna] Waiting for game to load (" << kInitialLoadWaitSec << "s)...\n";
    for (int i = 0; i < kInitialLoadWaitSec * 10 && !shouldStop_.load(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    if (shouldStop_.load()) {
        return;
    }

    baseDlls_ = MinecraftProcess::getLoadedDlls(processId_);
    std::cout << "[Echidna] Base DLLs registered: " << baseDlls_.size() << "\n";
    std::cout << "[Echidna] Monitoring active...\n";

    while (!shouldStop_.load()) {
        if (!MinecraftProcess::isProcessRunning(processHandle_)) {
            std::cout << "[Echidna] Minecraft closed.\n";
            EchidnaPacket discPkt = EchidnaPacket::createDisconnect(
                DisconnectReason::GameExit,
                player_,
                getCurrentTimestampMs());
            networkClient_.sendPacket(discPkt);
            break;
        }

        checkXboxAccountSwitch();

        ++heartbeatTicks_;
        if (heartbeatTicks_ >= static_cast<unsigned int>(kHeartbeatIntervalTicks)) {
            EchidnaPacket hbPkt = EchidnaPacket::createHeartbeat(
                player_, getCurrentTimestampMs(), heartbeatTicks_);
            networkClient_.sendPacket(hbPkt);
            heartbeatTicks_ = 0;
        }

        reportNewDlls(MinecraftProcess::getLoadedDlls(processId_));

        for (int i = 0; i < kCheckIntervalMs / 100 && !shouldStop_.load(); ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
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
    if (currentXboxUser != "Unknown" && currentXboxUser != player_) {
        std::cout << "\n[Echidna] Xbox Account Switch:\n"
                  << "  Old account: " << player_ << "\n"
                  << "  New account: " << currentXboxUser << "\n";

        EchidnaPacket switchPacket = EchidnaPacket::createXboxSwitch(
            player_, currentXboxUser, getCurrentTimestampMs());
        networkClient_.sendPacket(switchPacket);

        player_ = std::move(currentXboxUser);
    }
}

void MinecraftMonitor::reportNewDlls(const std::set<std::string>& currentDlls) {
    for (const auto& dll : currentDlls) {
        if (baseDlls_.find(dll) != baseDlls_.end() ||
            reportedDlls_.find(dll) != reportedDlls_.end()) {
            continue;
        }

        reportedDlls_.insert(dll);

        std::string extraData = "DLL Injection: " + dll;
        EchidnaPacket flagPacket = EchidnaPacket::createViolationFlag("EA001", dll, player_, processId_, getCurrentTimestampMs(), extraData);
        networkClient_.sendPacket(flagPacket);
    }
}

} // namespace echidna