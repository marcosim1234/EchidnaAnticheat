#include "echidna/minecraft_monitor.h"

#include <chrono>
#include <iostream>
#include <thread>
#include <utility>

namespace echidna {

MinecraftMonitor::MinecraftMonitor(const MinecraftProcess& process,
                                   const UdpReporter& reporter,
                                   std::string player)
    : process_(process), reporter_(reporter), player_(std::move(player)) {}

void MinecraftMonitor::run() {
    std::cout << "[Echidna] Waiting for Minecraft.Windows.exe...\n";

    while (processId_ == 0) {
        processId_ = process_.findProcessId();
        if (processId_ == 0) {
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    }

    std::cout << "[Echidna] Minecraft detected (PID: " << processId_ << ")\n";
    std::cout << "[Echidna] Waiting for Minecraft to fully load...\n";
    std::this_thread::sleep_for(std::chrono::seconds(10));

    baseDlls_ = process_.getLoadedDlls(processId_);
    std::cout << "[Echidna] Base DLLs registered: " << baseDlls_.size() << "\n";
    std::cout << "[Echidna] Monitoring...\n";

    while (process_.findProcessId() != 0) {
        ++heartbeatTicks_;
        if (heartbeatTicks_ >= 2) {
            reporter_.sendHeartbeat(player_);
            heartbeatTicks_ = 0;
        }

        reportNewDlls(process_.getLoadedDlls(processId_));
        std::this_thread::sleep_for(std::chrono::seconds(3));
    }

    std::cout << "[Echidna] Minecraft closed. Exiting.\n";
    std::this_thread::sleep_for(std::chrono::seconds(5));
}

void MinecraftMonitor::reportNewDlls(const std::set<std::string>& currentDlls) {
    for (const auto& dll : currentDlls) {
        if (baseDlls_.find(dll) != baseDlls_.end() ||
            reportedDlls_.find(dll) != reportedDlls_.end()) {
            continue;
        }

        reportedDlls_.insert(dll);
        std::cout << "[!] Flag EA001 para el jugador: " << player_
                  << " | DLL sospechosa: " << dll << "\n";
        reporter_.sendReport("EA001", dll, player_);
    }
}

}