#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "echidna/config.h"
#include "echidna/packets.h"

namespace echidna {

class NetworkClient {
public:
    using PacketCallback = std::function<void(const EchidnaPacket&)>;

    NetworkClient();
    ~NetworkClient();

    NetworkClient(const NetworkClient&) = delete;
    NetworkClient& operator=(const NetworkClient&) = delete;

    bool init(const std::string& hostOrIp = kDefaultServerIp, int port = kServerPort);
    void sendPacket(const EchidnaPacket& packet);
    void startReceiver(PacketCallback callback);
    void stop();

    bool isConnected() const { return socketHandle_ != INVALID_SOCKET; }
    const std::string& getResolvedIp() const { return resolvedIp_; }
    int getServerPort() const { return serverPort_; }

private:
    void receiverLoop();

    SOCKET socketHandle_ = INVALID_SOCKET;
    sockaddr_in serverAddr_{};
    std::string resolvedIp_;
    int serverPort_ = kServerPort;
    std::mutex sendMutex_;
    std::atomic<bool> running_{false};
    std::thread receiverThread_;
    PacketCallback callback_;
};

} // namespace echidna
