#define WIN32_LEAN_AND_MEAN
#pragma comment(lib, "ws2_32.lib")

#include <winsock2.h>
#include <windows.h>

#include <iostream>
#include <memory>
#include <string>

#include "echidna/config.h"
#include "echidna/minecraft_monitor.h"
#include "echidna/minecraft_process.h"
#include "echidna/network_client.h"
#include "echidna/packets.h"
#include "echidna/xbox_identity.h"

namespace {

std::unique_ptr<echidna::NetworkClient> g_networkClient;
std::unique_ptr<echidna::MinecraftMonitor> g_monitor;
std::string g_currentPlayer;

BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType) {
    switch (ctrlType) {
        case CTRL_C_EVENT:
        case CTRL_BREAK_EVENT:
        case CTRL_CLOSE_EVENT:
        case CTRL_LOGOFF_EVENT:
        case CTRL_SHUTDOWN_EVENT:
            std::cout << "\n[Echidna] Shutdown signal detected. Notifying server...\n";
            if (g_networkClient && g_networkClient->isConnected()) {
                echidna::EchidnaPacket discPkt = echidna::EchidnaPacket::createDisconnect(
                    echidna::DisconnectReason::ClientStop,
                    g_currentPlayer,
                    echidna::getCurrentTimestampMs());
                g_networkClient->sendPacket(discPkt);
            }
            if (g_monitor) {
                g_monitor->stop();
            }
            if (g_networkClient) {
                g_networkClient->stop();
            }
            return TRUE;
        default:
            return FALSE;
    }
}

} // namespace

int main() {
    std::cout << "========================================\n";
    std::cout << "        ECHIDNA CLIENT ANTICHEAT        \n";
    std::cout << "              Version " << echidna::kClientVersion << "            \n";
    std::cout << "========================================\n\n";

    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "[Echidna] Error: Failed to initialize Winsock.\n";
        return 1;
    }

    g_currentPlayer = echidna::getXboxUsername();
    const std::string hwid = echidna::getHardwareId();
    const std::string osInfo = echidna::getOSInfo();

    std::cout << "[Echidna] Player: " << g_currentPlayer << "\n";
    std::cout << "[Echidna] HWID:   " << hwid << "\n";
    std::cout << "[Echidna] OS:     " << osInfo << "\n\n";

    if (g_currentPlayer == "Unknown" || g_currentPlayer == "Desconocido") {
        std::cout << "[Echidna] Error: Could not retrieve Xbox player Gamertag.\n";
        std::cout << "[Echidna] Make sure you are logged in to the Windows Xbox App.\n";
        std::cout << "Press Enter to exit...";
        std::cin.get();
        WSACleanup();
        return 1;
    }

    echidna::MinecraftProcess minecraft;
    DWORD existingPid = minecraft.findProcessId();
    if (existingPid != 0) {
        std::cout << "[Echidna] Error: Minecraft is already running (PID: " << existingPid << ").\n";
        std::cout << "[Echidna] Please close Minecraft and start the anticheat first.\n";
        std::cout << "Press Enter to exit...";
        std::cin.get();
        WSACleanup();
        return 1;
    }

    g_networkClient = std::make_unique<echidna::NetworkClient>();
    if (!g_networkClient->init(echidna::kServerIp, echidna::kServerPort)) {
        std::cerr << "[Echidna] Warning: Could not connect to anticheat server ("
                  << echidna::kServerIp << ":" << echidna::kServerPort << ").\n";
    }

    SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);

    std::cout << "[Echidna] Sending ClientCreationPacket to server...\n";
    echidna::EchidnaPacket creationPacket = echidna::EchidnaPacket::createClientCreation(
        g_currentPlayer,
        echidna::kClientVersion,
        osInfo,
        0,
        echidna::getCurrentTimestampMs(),
        hwid);
    g_networkClient->sendPacket(creationPacket);

    g_monitor = std::make_unique<echidna::MinecraftMonitor>(minecraft, *g_networkClient, g_currentPlayer);
    g_monitor->run();

    echidna::EchidnaPacket disconnectPacket = echidna::EchidnaPacket::createDisconnect(
        echidna::DisconnectReason::ClientStop,
        g_currentPlayer,
        echidna::getCurrentTimestampMs());
    g_networkClient->sendPacket(disconnectPacket);

    g_networkClient->stop();
    WSACleanup();

    std::cout << "[Echidna] Process finished. Goodbye!\n";
    std::cin.get();
    return 0;
}
