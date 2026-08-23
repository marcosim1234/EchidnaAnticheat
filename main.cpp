#define WIN32_LEAN_AND_MEAN
#pragma comment(lib, "ws2_32.lib")

#include "echidna/minecraft_monitor.h"
#include "echidna/minecraft_process.h"
#include "echidna/udp_reporter.h"
#include "echidna/xbox_identity.h"

#include <winsock2.h>

#include <iostream>
#include <string>

int main() {
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "[Echidna] No se pudo iniciar Winsock.\n";
        return 1;
    }

    const std::string player = echidna::getXboxUsername();
    std::cout << "[Echidna] Jugador: " << player << "\n";

    if (player == "Desconocido") {
        std::cout << "[Echidna] Error: No se pudo obtener el nombre del jugador.\n";
        std::cout << "[Echidna] Asegurate de haber iniciado sesion en Xbox Live.\n";
        std::cout << "Presiona Enter para salir...";
        std::cin.get();
        WSACleanup();
        return 1;
    }

    echidna::MinecraftProcess minecraft;
    if (minecraft.findProcessId() != 0) {
        std::cout << "[Echidna] Error: Minecraft ya esta ejecutandose.\n";
        std::cout << "[Echidna] Cierra Minecraft y abre el anticheat primero.\n";
        std::cout << "Presiona Enter para salir...";
        std::cin.get();
        WSACleanup();
        return 1;
    }

    echidna::UdpReporter reporter;
    echidna::MinecraftMonitor monitor(minecraft, reporter, player);
    monitor.run();

    WSACleanup();
    return 0;
}
