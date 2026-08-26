#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "echidna/proto_codec.h"

namespace echidna {

enum class PacketType : uint32_t {
    Unknown = 0,
    ClientCreation = 1,
    ViolationFlag = 2,
    ClientXboxSwitch = 3,
    Disconnect = 4,
    Heartbeat = 5
};

enum class DisconnectReason : uint32_t {
    Unknown = 0,
    ClientStop = 1,
    GameExit = 2,
    ServerTerminate = 3,
    ViolationKick = 4
};

inline const char* disconnectReasonToString(DisconnectReason reason) {
    switch (reason) {
        case DisconnectReason::ClientStop: return "CLIENT_STOP";
        case DisconnectReason::GameExit: return "GAME_EXIT";
        case DisconnectReason::ServerTerminate: return "SERVER_TERMINATE";
        case DisconnectReason::ViolationKick: return "VIOLATION_KICK";
        default: return "UNKNOWN";
    }
}

struct ClientCreationPacket {
    std::string player;
    std::string client_version;
    std::string os_info;
    uint32_t minecraft_pid = 0;
    uint64_t timestamp = 0;
    std::string hardware_id;

    void serialize(ProtoWriter& writer) const;
    bool deserialize(ProtoReader& reader);
};

struct ViolationFlagPacket {
    std::string flag_code;
    std::string details;
    std::string player;
    uint32_t process_id = 0;
    uint64_t timestamp = 0;
    std::string extra_data;
    uint64_t file_size = 0;

    void serialize(ProtoWriter& writer) const;
    bool deserialize(ProtoReader& reader);
};

struct ClientXboxSwitchPacket {
    std::string old_player;
    std::string new_player;
    uint64_t timestamp = 0;

    void serialize(ProtoWriter& writer) const;
    bool deserialize(ProtoReader& reader);
};

struct DisconnectPacket {
    DisconnectReason reason = DisconnectReason::Unknown;
    std::string player;
    uint64_t timestamp = 0;

    void serialize(ProtoWriter& writer) const;
    bool deserialize(ProtoReader& reader);
};

struct HeartbeatPacket {
    std::string player;
    uint64_t timestamp = 0;
    uint32_t tick = 0;

    void serialize(ProtoWriter& writer) const;
    bool deserialize(ProtoReader& reader);
};

struct EchidnaPacket {
    PacketType type = PacketType::Unknown;

    ClientCreationPacket client_creation;
    ViolationFlagPacket violation_flag;
    ClientXboxSwitchPacket xbox_switch;
    DisconnectPacket disconnect;
    HeartbeatPacket heartbeat;

    std::vector<uint8_t> serialize() const;
    bool deserialize(const uint8_t* data, size_t size);
    bool deserialize(const std::vector<uint8_t>& buffer);

    static EchidnaPacket createClientCreation(const std::string& player,
                                              const std::string& version,
                                              const std::string& osInfo,
                                              uint32_t pid,
                                              uint64_t timestamp,
                                              const std::string& hwid);

    static EchidnaPacket createViolationFlag(const std::string& flagCode,
                                            const std::string& details,
                                            const std::string& player,
                                            uint32_t pid,
                                            uint64_t timestamp,
                                            const std::string& extraData = "",
                                            uint64_t fileSize = 0);

    static EchidnaPacket createXboxSwitch(const std::string& oldPlayer,
                                         const std::string& newPlayer,
                                         uint64_t timestamp);

    static EchidnaPacket createDisconnect(DisconnectReason reason,
                                          const std::string& player,
                                          uint64_t timestamp);

    static EchidnaPacket createHeartbeat(const std::string& player,
                                         uint64_t timestamp,
                                         uint32_t tick);
};

} // namespace echidna
