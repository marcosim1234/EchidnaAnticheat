#include <iostream>
#include <cassert>
#include <iomanip>

#include "echidna/packets.h"
#include "echidna/proto_codec.h"

void printHex(const std::vector<uint8_t>& data) {
    for (uint8_t b : data) {
        std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(b) << " ";
    }
    std::cout << std::dec << "\n";
}

void testVarintEncoding() {
    std::cout << "[TEST] Varint Encoding & Decoding...\n";
    echidna::ProtoWriter writer;
    writer.writeVarint(0);
    writer.writeVarint(1);
    writer.writeVarint(127);
    writer.writeVarint(128);
    writer.writeVarint(300);
    writer.writeVarint(16384);
    writer.writeVarint(0x123456789ABCDEF0ULL);

    echidna::ProtoReader reader(writer.getBuffer());
    uint64_t val = 0;
    assert(reader.readVarint(val) && val == 0);
    assert(reader.readVarint(val) && val == 1);
    assert(reader.readVarint(val) && val == 127);
    assert(reader.readVarint(val) && val == 128);
    assert(reader.readVarint(val) && val == 300);
    assert(reader.readVarint(val) && val == 16384);
    assert(reader.readVarint(val) && val == 0x123456789ABCDEF0ULL);
    std::cout << "  -> Varint test passed.\n";
}

void testClientCreationPacket() {
    std::cout << "[TEST] ClientCreationPacket...\n";
    echidna::EchidnaPacket original = echidna::EchidnaPacket::createClientCreation(
        "SteveMC", "1.0.0", "Windows 11 x64", 12345, 1710000000000ULL, "HWID-ABCD-1234");

    std::vector<uint8_t> bytes = original.serialize();
    std::cout << "  Bytes (" << bytes.size() << " bytes): ";
    printHex(bytes);

    echidna::EchidnaPacket decoded;
    bool success = decoded.deserialize(bytes);
    assert(success);
    assert(decoded.type == echidna::PacketType::ClientCreation);
    assert(decoded.client_creation.player == "SteveMC");
    assert(decoded.client_creation.client_version == "1.0.0");
    assert(decoded.client_creation.os_info == "Windows 11 x64");
    assert(decoded.client_creation.minecraft_pid == 12345);
    assert(decoded.client_creation.timestamp == 1710000000000ULL);
    assert(decoded.client_creation.hardware_id == "HWID-ABCD-1234");
    std::cout << "  -> ClientCreationPacket test passed.\n";
}

void testViolationFlagPacket() {
    std::cout << "[TEST] ViolationFlagPacket...\n";
    echidna::EchidnaPacket original = echidna::EchidnaPacket::createViolationFlag(
        "EA001", "Horion.dll", "SteveMC", 12345, 1710000005000ULL, "DLL Injection: Horion.dll", 2457600ULL);

    std::vector<uint8_t> bytes = original.serialize();
    std::cout << "  Bytes (" << bytes.size() << " bytes): ";
    printHex(bytes);

    echidna::EchidnaPacket decoded;
    bool success = decoded.deserialize(bytes);
    assert(success);
    assert(decoded.type == echidna::PacketType::ViolationFlag);
    assert(decoded.violation_flag.flag_code == "EA001");
    assert(decoded.violation_flag.details == "Horion.dll");
    assert(decoded.violation_flag.player == "SteveMC");
    assert(decoded.violation_flag.process_id == 12345);
    assert(decoded.violation_flag.timestamp == 1710000005000ULL);
    assert(decoded.violation_flag.extra_data == "DLL Injection: Horion.dll");
    assert(decoded.violation_flag.file_size == 2457600ULL);
    std::cout << "  -> ViolationFlagPacket test passed.\n";
}

void testClientXboxSwitchPacket() {
    std::cout << "[TEST] ClientXboxSwitchPacket...\n";
    echidna::EchidnaPacket original = echidna::EchidnaPacket::createXboxSwitch(
        "SteveMC", "AlexMC", 1710000010000ULL);

    std::vector<uint8_t> bytes = original.serialize();
    std::cout << "  Bytes (" << bytes.size() << " bytes): ";
    printHex(bytes);

    echidna::EchidnaPacket decoded;
    bool success = decoded.deserialize(bytes);
    assert(success);
    assert(decoded.type == echidna::PacketType::ClientXboxSwitch);
    assert(decoded.xbox_switch.old_player == "SteveMC");
    assert(decoded.xbox_switch.new_player == "AlexMC");
    assert(decoded.xbox_switch.timestamp == 1710000010000ULL);
    std::cout << "  -> ClientXboxSwitchPacket test passed.\n";
}

void testDisconnectPacket() {
    std::cout << "[TEST] DisconnectPacket (Integral Reason)...\n";
    echidna::EchidnaPacket original = echidna::EchidnaPacket::createDisconnect(
        echidna::DisconnectReason::ServerTerminate,
        "SteveMC",
        1710000015000ULL);

    std::vector<uint8_t> bytes = original.serialize();
    std::cout << "  Bytes (" << bytes.size() << " bytes): ";
    printHex(bytes);

    echidna::EchidnaPacket decoded;
    bool success = decoded.deserialize(bytes);
    assert(success);
    assert(decoded.type == echidna::PacketType::Disconnect);
    assert(decoded.disconnect.reason == echidna::DisconnectReason::ServerTerminate);
    assert(decoded.disconnect.player == "SteveMC");
    assert(decoded.disconnect.timestamp == 1710000015000ULL);
    std::cout << "  -> DisconnectPacket test passed.\n";
}

int main() {
    std::cout << "=== RUNNING PROTOBUF & PACKET TESTS ===\n\n";
    testVarintEncoding();
    testClientCreationPacket();
    testViolationFlagPacket();
    testClientXboxSwitchPacket();
    testDisconnectPacket();
    std::cout << "\n>>> ALL 5 TESTS PASSED SUCCESSFULLY! <<<\n";
    return 0;
}
