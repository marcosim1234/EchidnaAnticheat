#pragma once

#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "echidna/packets.h"

namespace echidna {

// EA001 detects DLL injection by reporting DLLs loaded into Minecraft after
// the initial module snapshot, excluding modules that have already been reported.
class EA001Detection {
public:
    static constexpr const char* kFlagCode = "EA001";

    static std::vector<EchidnaPacket> detect(
        const std::set<std::string>& baseDlls,
        const std::set<std::string>& currentDlls,
        std::set<std::string>& reportedDlls,
        const std::string& player,
        uint32_t processId,
        uint64_t timestamp);
};

} // namespace echidna