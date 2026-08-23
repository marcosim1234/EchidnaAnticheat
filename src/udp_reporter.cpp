#define WIN32_LEAN_AND_MEAN

#include "echidna/udp_reporter.h"

#include "echidna/config.h"

#include <winsock2.h>
#include <ws2tcpip.h>

namespace echidna {

void UdpReporter::sendReport(const std::string& flag, const std::string& dll,
                             const std::string& player) const {
    send(flag + "|" + player + "|" + dll);
}

void UdpReporter::sendHeartbeat(const std::string& player) const {
    send("HEARTBEAT|" + player + "|alive");
}

void UdpReporter::send(const std::string& message) const {
    SOCKET socketHandle = socket(AF_INET, SOCK_DGRAM, 0);
    if (socketHandle == INVALID_SOCKET) {
        return;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(kServerPort);
    inet_pton(AF_INET, kServerIp, &address.sin_addr);

    sendto(socketHandle, message.c_str(), static_cast<int>(message.size()), 0,
           reinterpret_cast<const sockaddr*>(&address), sizeof(address));
    closesocket(socketHandle);
}

}