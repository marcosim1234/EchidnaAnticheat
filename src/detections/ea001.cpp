#include "echidna/detections/ea001.h"

namespace echidna {

std::vector<EchidnaPacket> EA001Detection::detect(
    const std::set<std::string>& baseDlls,
    const std::set<std::string>& currentDlls,
    std::set<std::string>& reportedDlls,
    const std::string& player,
    uint32_t processId,
    uint64_t timestamp) {
    std::vector<EchidnaPacket> flags;

    for (const auto& dll : currentDlls) {
        if (baseDlls.find(dll) != baseDlls.end() ||
            reportedDlls.find(dll) != reportedDlls.end()) {
            continue;
        }

        reportedDlls.insert(dll);

        flags.push_back(EchidnaPacket::createViolationFlag(
            kFlagCode,
            dll,
            player,
            processId,
            timestamp,
            "DLL Injection: " + dll));
    }

    return flags;
}

} // namespace echidna