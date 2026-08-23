#include "echidna/udp_reporter.h"

#include "echidna/network_client.h"
#include "echidna/packets.h"
#include "echidna/xbox_identity.h"

namespace echidna {

UdpReporter::UdpReporter(NetworkClient& client) : client_(client) {}

void UdpReporter::sendReport(const std::string& flag, const std::string& dll,
                             const std::string& player, uint32_t pid) const {
    uint64_t timestamp = getCurrentTimestampMs();
    EchidnaPacket packet = EchidnaPacket::createViolationFlag(
        flag, dll, player, pid, timestamp, "Echidna DLL Monitor");
    client_.sendPacket(packet);
}

void UdpReporter::sendHeartbeat(const std::string& player, uint32_t tick) const {
    uint64_t timestamp = getCurrentTimestampMs();
    EchidnaPacket packet = EchidnaPacket::createHeartbeat(player, timestamp, tick);
    client_.sendPacket(packet);
}

} // namespace echidna