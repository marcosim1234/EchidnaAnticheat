#define WIN32_LEAN_AND_MEAN
#include "echidna/network_client.h"

#include <iostream>

namespace echidna {

NetworkClient::NetworkClient() = default;

NetworkClient::~NetworkClient() {
    stop();
}

bool NetworkClient::init(const std::string& hostOrIp, int defaultPort) {
    socketHandle_ = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socketHandle_ == INVALID_SOCKET) {
        std::cerr << "[Echidna][Network] Error creating UDP socket: " << WSAGetLastError() << "\n";
        return false;
    }

    DWORD timeoutMs = 500;
    setsockopt(socketHandle_, SOL_SOCKET, SO_RCVTIMEO,
               reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs));

    std::string host = hostOrIp;
    int port = defaultPort;

    size_t colonPos = host.find(':');
    if (colonPos != std::string::npos) {
        try {
            port = std::stoi(host.substr(colonPos + 1));
            host = host.substr(0, colonPos);
        } catch (...) {
            port = defaultPort;
        }
    }

    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;
    addrinfo* result = nullptr;

    char portStr[16] = {};
    snprintf(portStr, sizeof(portStr), "%d", port);

    if (getaddrinfo(host.c_str(), portStr, &hints, &result) != 0 || !result) {
        std::cerr << "[Echidna][Network] Failed to resolve domain or IP: " << host << "\n";
        closesocket(socketHandle_);
        socketHandle_ = INVALID_SOCKET;
        return false;
    }

    serverAddr_ = *reinterpret_cast<sockaddr_in*>(result->ai_addr);

    char resolvedBuf[INET_ADDRSTRLEN] = {};
    inet_ntop(AF_INET, &(serverAddr_.sin_addr), resolvedBuf, INET_ADDRSTRLEN);
    resolvedIp_ = resolvedBuf;
    serverPort_ = port;

    freeaddrinfo(result);
    return true;
}

void NetworkClient::sendPacket(const EchidnaPacket& packet) {
    if (socketHandle_ == INVALID_SOCKET) {
        return;
    }

    std::vector<uint8_t> payload = packet.serialize();
    if (payload.empty()) {
        return;
    }

    std::lock_guard<std::mutex> lock(sendMutex_);
    sendto(socketHandle_,
           reinterpret_cast<const char*>(payload.data()),
           static_cast<int>(payload.size()),
           0,
           reinterpret_cast<const sockaddr*>(&serverAddr_),
           sizeof(serverAddr_));
}

void NetworkClient::startReceiver(PacketCallback callback) {
    if (running_.load() || socketHandle_ == INVALID_SOCKET) {
        return;
    }

    callback_ = std::move(callback);
    running_.store(true);
    receiverThread_ = std::thread(&NetworkClient::receiverLoop, this);
}

void NetworkClient::stop() {
    if (!running_.load() && socketHandle_ == INVALID_SOCKET) {
        return;
    }

    running_.store(false);

    if (socketHandle_ != INVALID_SOCKET) {
        closesocket(socketHandle_);
        socketHandle_ = INVALID_SOCKET;
    }

    if (receiverThread_.joinable()) {
        receiverThread_.join();
    }
}

void NetworkClient::receiverLoop() {
    std::vector<uint8_t> recvBuffer(65536);
    sockaddr_in senderAddr{};
    int senderLen = sizeof(senderAddr);

    while (running_.load()) {
        int bytesRead = recvfrom(socketHandle_,
                                 reinterpret_cast<char*>(recvBuffer.data()),
                                 static_cast<int>(recvBuffer.size()),
                                 0,
                                 reinterpret_cast<sockaddr*>(&senderAddr),
                                 &senderLen);

        if (bytesRead > 0) {
            EchidnaPacket packet;
            if (packet.deserialize(recvBuffer.data(), static_cast<size_t>(bytesRead))) {
                if (callback_) {
                    callback_(packet);
                }
            }
        }
    }
}

} // namespace echidna
