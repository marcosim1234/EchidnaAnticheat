#include "echidna/packets.h"

#include <iostream>

namespace echidna {

void ClientCreationPacket::serialize(ProtoWriter& writer) const {
    if (!player.empty()) writer.writeString(1, player);
    if (!client_version.empty()) writer.writeString(2, client_version);
    if (!os_info.empty()) writer.writeString(3, os_info);
    if (minecraft_pid != 0) writer.writeUInt32(4, minecraft_pid);
    if (timestamp != 0) writer.writeUInt64(5, timestamp);
    if (!hardware_id.empty()) writer.writeString(6, hardware_id);
}

bool ClientCreationPacket::deserialize(ProtoReader& reader) {
    uint32_t fieldNumber = 0;
    WireType wireType = WireType::Varint;

    while (reader.hasMore()) {
        if (!reader.readTag(fieldNumber, wireType)) return false;

        switch (fieldNumber) {
            case 1:
                if (!reader.readString(player)) return false;
                break;
            case 2:
                if (!reader.readString(client_version)) return false;
                break;
            case 3:
                if (!reader.readString(os_info)) return false;
                break;
            case 4:
                if (!reader.readUInt32(minecraft_pid)) return false;
                break;
            case 5:
                if (!reader.readUInt64(timestamp)) return false;
                break;
            case 6:
                if (!reader.readString(hardware_id)) return false;
                break;
            default:
                if (!reader.skipField(wireType)) return false;
                break;
        }
    }

    if (reader.getRemaining() > 0) {
        std::cerr << "[Echidna][Protocol Debug] Still " << reader.getRemaining()
                  << " unread bytes in ClientCreationPacket payload!" << std::endl;
    }

    return true;
}

void ViolationFlagPacket::serialize(ProtoWriter& writer) const {
    if (!flag_code.empty()) writer.writeString(1, flag_code);
    if (!details.empty()) writer.writeString(2, details);
    if (!player.empty()) writer.writeString(3, player);
    if (process_id != 0) writer.writeUInt32(4, process_id);
    if (timestamp != 0) writer.writeUInt64(5, timestamp);
    if (!extra_data.empty()) writer.writeString(6, extra_data);
    if (file_size != 0) writer.writeUInt64(7, file_size);
}

bool ViolationFlagPacket::deserialize(ProtoReader& reader) {
    uint32_t fieldNumber = 0;
    WireType wireType = WireType::Varint;

    while (reader.hasMore()) {
        if (!reader.readTag(fieldNumber, wireType)) return false;

        switch (fieldNumber) {
            case 1:
                if (!reader.readString(flag_code)) return false;
                break;
            case 2:
                if (!reader.readString(details)) return false;
                break;
            case 3:
                if (!reader.readString(player)) return false;
                break;
            case 4:
                if (!reader.readUInt32(process_id)) return false;
                break;
            case 5:
                if (!reader.readUInt64(timestamp)) return false;
                break;
            case 6:
                if (!reader.readString(extra_data)) return false;
                break;
            case 7:
                if (!reader.readUInt64(file_size)) return false;
                break;
            default:
                if (!reader.skipField(wireType)) return false;
                break;
        }
    }

    if (reader.getRemaining() > 0) {
        std::cerr << "[Echidna][Protocol Debug] Still " << reader.getRemaining()
                  << " unread bytes in ViolationFlagPacket payload!" << std::endl;
    }

    return true;
}

void ClientXboxSwitchPacket::serialize(ProtoWriter& writer) const {
    if (!old_player.empty()) writer.writeString(1, old_player);
    if (!new_player.empty()) writer.writeString(2, new_player);
    if (timestamp != 0) writer.writeUInt64(3, timestamp);
}

bool ClientXboxSwitchPacket::deserialize(ProtoReader& reader) {
    uint32_t fieldNumber = 0;
    WireType wireType = WireType::Varint;

    while (reader.hasMore()) {
        if (!reader.readTag(fieldNumber, wireType)) return false;

        switch (fieldNumber) {
            case 1:
                if (!reader.readString(old_player)) return false;
                break;
            case 2:
                if (!reader.readString(new_player)) return false;
                break;
            case 3:
                if (!reader.readUInt64(timestamp)) return false;
                break;
            default:
                if (!reader.skipField(wireType)) return false;
                break;
        }
    }

    if (reader.getRemaining() > 0) {
        std::cerr << "[Echidna][Protocol Debug] Still " << reader.getRemaining()
                  << " unread bytes in ClientXboxSwitchPacket payload!" << std::endl;
    }

    return true;
}

void DisconnectPacket::serialize(ProtoWriter& writer) const {
    if (reason != DisconnectReason::Unknown) {
        writer.writeUInt32(1, static_cast<uint32_t>(reason));
    }
    if (!player.empty()) writer.writeString(2, player);
    if (timestamp != 0) writer.writeUInt64(3, timestamp);
}

bool DisconnectPacket::deserialize(ProtoReader& reader) {
    uint32_t fieldNumber = 0;
    WireType wireType = WireType::Varint;

    while (reader.hasMore()) {
        if (!reader.readTag(fieldNumber, wireType)) return false;

        switch (fieldNumber) {
            case 1: {
                uint32_t reasonVal = 0;
                if (!reader.readUInt32(reasonVal)) return false;
                reason = static_cast<DisconnectReason>(reasonVal);
                break;
            }
            case 2:
                if (!reader.readString(player)) return false;
                break;
            case 3:
                if (!reader.readUInt64(timestamp)) return false;
                break;
            default:
                if (!reader.skipField(wireType)) return false;
                break;
        }
    }

    if (reader.getRemaining() > 0) {
        std::cerr << "[Echidna][Protocol Debug] Still " << reader.getRemaining()
                  << " unread bytes in DisconnectPacket payload!" << std::endl;
    }

    return true;
}

void HeartbeatPacket::serialize(ProtoWriter& writer) const {
    if (!player.empty()) writer.writeString(1, player);
    if (timestamp != 0) writer.writeUInt64(2, timestamp);
    if (tick != 0) writer.writeUInt32(3, tick);
}

bool HeartbeatPacket::deserialize(ProtoReader& reader) {
    uint32_t fieldNumber = 0;
    WireType wireType = WireType::Varint;

    while (reader.hasMore()) {
        if (!reader.readTag(fieldNumber, wireType)) return false;

        switch (fieldNumber) {
            case 1:
                if (!reader.readString(player)) return false;
                break;
            case 2:
                if (!reader.readUInt64(timestamp)) return false;
                break;
            case 3:
                if (!reader.readUInt32(tick)) return false;
                break;
            default:
                if (!reader.skipField(wireType)) return false;
                break;
        }
    }

    if (reader.getRemaining() > 0) {
        std::cerr << "[Echidna][Protocol Debug] Still " << reader.getRemaining()
                  << " unread bytes in HeartbeatPacket payload!" << std::endl;
    }

    return true;
}

std::vector<uint8_t> EchidnaPacket::serialize() const {
    ProtoWriter rootWriter;
    if (type != PacketType::Unknown) {
        rootWriter.writeUInt32(1, static_cast<uint32_t>(type));
    }

    ProtoWriter payloadWriter;
    switch (type) {
        case PacketType::ClientCreation:
            client_creation.serialize(payloadWriter);
            rootWriter.writeRawMessage(2, payloadWriter.getBuffer());
            break;
        case PacketType::ViolationFlag:
            violation_flag.serialize(payloadWriter);
            rootWriter.writeRawMessage(3, payloadWriter.getBuffer());
            break;
        case PacketType::ClientXboxSwitch:
            xbox_switch.serialize(payloadWriter);
            rootWriter.writeRawMessage(4, payloadWriter.getBuffer());
            break;
        case PacketType::Disconnect:
            disconnect.serialize(payloadWriter);
            rootWriter.writeRawMessage(5, payloadWriter.getBuffer());
            break;
        case PacketType::Heartbeat:
            heartbeat.serialize(payloadWriter);
            rootWriter.writeRawMessage(6, payloadWriter.getBuffer());
            break;
        default:
            break;
    }

    return rootWriter.takeBuffer();
}

bool EchidnaPacket::deserialize(const uint8_t* data, size_t size) {
    ProtoReader reader(data, size);
    uint32_t fieldNumber = 0;
    WireType wireType = WireType::Varint;

    while (reader.hasMore()) {
        if (!reader.readTag(fieldNumber, wireType)) {
            std::cerr << "[Echidna][Protocol Debug] Failed to read packet header tag! (" 
                      << reader.getRemaining() << " bytes remaining)" << std::endl;
            return false;
        }

        switch (fieldNumber) {
            case 1: {
                uint32_t typeVal = 0;
                if (!reader.readUInt32(typeVal)) return false;
                type = static_cast<PacketType>(typeVal);
                break;
            }
            case 2: {
                std::vector<uint8_t> subBytes;
                if (!reader.readSubMessage(subBytes)) return false;
                ProtoReader subReader(subBytes);
                if (!client_creation.deserialize(subReader)) return false;
                type = PacketType::ClientCreation;
                break;
            }
            case 3: {
                std::vector<uint8_t> subBytes;
                if (!reader.readSubMessage(subBytes)) return false;
                ProtoReader subReader(subBytes);
                if (!violation_flag.deserialize(subReader)) return false;
                type = PacketType::ViolationFlag;
                break;
            }
            case 4: {
                std::vector<uint8_t> subBytes;
                if (!reader.readSubMessage(subBytes)) return false;
                ProtoReader subReader(subBytes);
                if (!xbox_switch.deserialize(subReader)) return false;
                type = PacketType::ClientXboxSwitch;
                break;
            }
            case 5: {
                std::vector<uint8_t> subBytes;
                if (!reader.readSubMessage(subBytes)) return false;
                ProtoReader subReader(subBytes);
                if (!disconnect.deserialize(subReader)) return false;
                type = PacketType::Disconnect;
                break;
            }
            case 6: {
                std::vector<uint8_t> subBytes;
                if (!reader.readSubMessage(subBytes)) return false;
                ProtoReader subReader(subBytes);
                if (!heartbeat.deserialize(subReader)) return false;
                type = PacketType::Heartbeat;
                break;
            }
            default:
                if (!reader.skipField(wireType)) return false;
                break;
        }
    }

    if (reader.getRemaining() > 0) {
        std::cerr << "[Echidna][Protocol Debug] Still " << reader.getRemaining()
                  << " unread bytes remaining in packet buffer!" << std::endl;
    }

    return true;
}

bool EchidnaPacket::deserialize(const std::vector<uint8_t>& buffer) {
    return deserialize(buffer.data(), buffer.size());
}

EchidnaPacket EchidnaPacket::createClientCreation(const std::string& player,
                                                  const std::string& version,
                                                  const std::string& osInfo,
                                                  uint32_t pid,
                                                  uint64_t timestamp,
                                                  const std::string& hwid) {
    EchidnaPacket pkt;
    pkt.type = PacketType::ClientCreation;
    pkt.client_creation.player = player;
    pkt.client_creation.client_version = version;
    pkt.client_creation.os_info = osInfo;
    pkt.client_creation.minecraft_pid = pid;
    pkt.client_creation.timestamp = timestamp;
    pkt.client_creation.hardware_id = hwid;
    return pkt;
}

EchidnaPacket EchidnaPacket::createViolationFlag(const std::string& flagCode,
                                                const std::string& details,
                                                const std::string& player,
                                                uint32_t pid,
                                                uint64_t timestamp,
                                                const std::string& extraData,
                                                uint64_t fileSize) {
    EchidnaPacket pkt;
    pkt.type = PacketType::ViolationFlag;
    pkt.violation_flag.flag_code = flagCode;
    pkt.violation_flag.details = details;
    pkt.violation_flag.player = player;
    pkt.violation_flag.process_id = pid;
    pkt.violation_flag.timestamp = timestamp;
    pkt.violation_flag.extra_data = extraData;
    pkt.violation_flag.file_size = fileSize;
    return pkt;
}

EchidnaPacket EchidnaPacket::createXboxSwitch(const std::string& oldPlayer,
                                             const std::string& newPlayer,
                                             uint64_t timestamp) {
    EchidnaPacket pkt;
    pkt.type = PacketType::ClientXboxSwitch;
    pkt.xbox_switch.old_player = oldPlayer;
    pkt.xbox_switch.new_player = newPlayer;
    pkt.xbox_switch.timestamp = timestamp;
    return pkt;
}

EchidnaPacket EchidnaPacket::createDisconnect(DisconnectReason reason,
                                              const std::string& player,
                                              uint64_t timestamp) {
    EchidnaPacket pkt;
    pkt.type = PacketType::Disconnect;
    pkt.disconnect.reason = reason;
    pkt.disconnect.player = player;
    pkt.disconnect.timestamp = timestamp;
    return pkt;
}

EchidnaPacket EchidnaPacket::createHeartbeat(const std::string& player,
                                             uint64_t timestamp,
                                             uint32_t tick) {
    EchidnaPacket pkt;
    pkt.type = PacketType::Heartbeat;
    pkt.heartbeat.player = player;
    pkt.heartbeat.timestamp = timestamp;
    pkt.heartbeat.tick = tick;
    return pkt;
}

} // namespace echidna
