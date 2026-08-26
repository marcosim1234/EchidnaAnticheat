#include "echidna/detections/ea001.h"

#include <iostream>

namespace echidna {

std::vector<EchidnaPacket> EA001Detection::detect(
    const std::set<std::string>& baseDlls,
    const std::vector<ModuleInfo>& currentModules,
    std::set<std::string>& reportedDlls,
    const std::string& player,
    uint32_t processId,
    uint64_t timestamp) {
    std::vector<EchidnaPacket> flags;

    for (const auto& mod : currentModules) {
        if (mod.isSystem) {
            continue;
        }

        if (baseDlls.find(mod.path) != baseDlls.end() ||
            reportedDlls.find(mod.path) != reportedDlls.end()) {
            continue;
        }

        reportedDlls.insert(mod.path);

        std::cout << "\n[!] ALERT Flag EA001 | Player: " << player
                  << " | Suspicious DLL: " << mod.name << "\n";

        flags.push_back(EchidnaPacket::createViolationFlag(
            kFlagCode,
            mod.name,
            player,
            processId,
            timestamp,
            "DLL Injection: " + mod.path));
    }

    return flags;
}

} // namespace echidna