#pragma once

#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "echidna/minecraft_process.h"
#include "echidna/packets.h"

namespace echidna {

class EA001Detection {
public:
    static constexpr const char* kFlagCode = "EA001";

    static std::vector<EchidnaPacket> detect(
        const std::set<std::string>& baseDlls,
        const std::vector<ModuleInfo>& currentModules,
        std::set<std::string>& reportedDlls,
        const std::string& player,
        uint32_t processId,
        uint64_t timestamp);
};

} // namespace echidna