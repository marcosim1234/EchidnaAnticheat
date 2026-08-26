# Echidna Anticheat (Client-Side for Minecraft Bedrock / MCPE)

**Echidna Anticheat** is a lightweight, high-performance client-side anticheat designed for real-time detection of unauthorized DLL injections and memory modifications in Minecraft Bedrock Edition (`Minecraft.Windows.exe`).

It communicates using **[Google Protocol Buffers (Wire Format Encoding)](https://protobuf.dev/programming-guides/encoding/)** over persistent sockets.

---

## 🚀 Key Features and Optimizations

- **Dynamic Server Session Lifecycle:**
  - Automatically detects when Minecraft attempts to connect to a server (monitoring active UDP/TCP multiplayer socket tables via IP Helper APIs).
  - Starts an active session and sends `ClientCreationPacket` upon server join.
  - Closes the session and sends `DisconnectPacket` when the player leaves the server or returns to the main menu.
- **O(1) Direct Process Monitoring:**
  - Uses direct process handles (`GetExitCodeProcess` / `WaitForSingleObject`) instead of repeatedly snapshotting all Windows system processes, achieving 0% unnecessary CPU usage.
- **Persistent Socket and Bidirectional Handling:**
  - Maintains an active UDP socket with a dedicated background receiver thread.
  - Allows the server to remotely terminate the Minecraft process via `DisconnectPacket` (`REASON_SERVER_TERMINATE`).
- **Real-Time Xbox Account Switch Detection (`ClientXboxSwitchPacket`):**
  - Monitors the Windows Xbox Live Gamertag. If the player changes accounts in the Xbox app while running, a switch packet is immediately dispatched.
- **Clean Signal Handling (`ConsoleCtrlHandler`):**
  - Intercepts `Ctrl+C` and console close events to notify the server with a `DisconnectPacket` before exiting.
- **Zero-Dependency Native Protobuf Codec:**
  - Built-in lightweight implementation of Google Protobuf wire encoding (Varints, Tags, and Length-delimited messages).

---

## 📦 Network Protocol: Google Protobuf Wire Format

All packets sent over the socket follow the binary encoding defined in the Google Protocol Buffers specification:

1. **Field Key (Tag):**
   ```
   tag = (field_number << 3) | wire_type
   ```
   Encoded as a `Varint`.

2. **Wire Types:**
   | Value | Wire Type | Used For | Format |
   |:---|:---|:---|:---|
   | `0` | `Varint` | `int32`, `int64`, `uint32`, `uint64`, `bool`, `enum` | LEB128 (7 bits per byte, MSB continuation bit) |
   | `2` | `Length-delimited` | `string`, `bytes`, Submessages | `Varint (length)` followed by payload bytes |

3. **Packet Wrapper (`EchidnaPacket`):**
   - **Field 1 (Varint):** `type` (`PacketType` enum: 1=ClientCreation, 2=ViolationFlag, 3=ClientXboxSwitch, 4=Disconnect, 5=Heartbeat)
   - **Fields 2..6 (Length-delimited):** Payload submessage corresponding to the packet type.

---

## 📑 Packet Definitions

### 1. `ClientCreationPacket`
- **Sender:** Client $\rightarrow$ Server.
- **Trigger:** Sent when Minecraft attempts to enter a server (starts a multiplayer session).

| Field | Number | Wire Type | Proto Type | Description |
|:---|:---|:---|:---|:---|
| `player` | 1 | Length-delimited (2) | `string` | Player Xbox Gamertag |
| `client_version` | 2 | Length-delimited (2) | `string` | Anticheat client version (e.g. `"1.0.0"`) |
| `os_info` | 3 | Length-delimited (2) | `string` | OS information (e.g. `"Windows x64"`) |
| `minecraft_pid` | 4 | Varint (0) | `uint32` | Minecraft process PID |
| `timestamp` | 5 | Varint (0) | `uint64` | Unix epoch timestamp in milliseconds |
| `hardware_id` | 6 | Length-delimited (2) | `string` | Unique hardware identifier |

---

### 2. `ViolationFlagPacket`
- **Sender:** Client $\rightarrow$ Server.
- **Trigger:** Sent during an active session whenever an unauthorized module or injected DLL is detected.

| Field | Number | Wire Type | Proto Type | Description |
|:---|:---|:---|:---|:---|
| `flag_code` | 1 | Length-delimited (2) | `string` | Flag code (e.g. `"EA001"`) |
| `details` | 2 | Length-delimited (2) | `string` | Injected DLL filename (e.g. `"cheat.dll"`) |
| `player` | 3 | Length-delimited (2) | `string` | Player Xbox Gamertag |
| `process_id` | 4 | Varint (0) | `uint32` | Process ID of Minecraft |
| `timestamp` | 5 | Varint (0) | `uint64` | Unix epoch timestamp in milliseconds |
| `extra_data` | 6 | Length-delimited (2) | `string` | Additional context (e.g. `"DLL Injection: cheat.dll"`) |
| `file_size` | 7 | Varint (0) | `uint64` | Injected DLL file size in bytes |

---

### 3. `ClientXboxSwitchPacket`
- **Sender:** Client $\rightarrow$ Server.
- **Trigger:** Sent when the player switches their active Xbox Live account in Windows.

| Field | Number | Wire Type | Proto Type | Description |
|:---|:---|:---|:---|:---|
| `old_player` | 1 | Length-delimited (2) | `string` | Previous Gamertag |
| `new_player` | 2 | Length-delimited (2) | `string` | New Gamertag |
| `timestamp` | 3 | Varint (0) | `uint64` | Unix epoch timestamp in milliseconds |

---

### 4. `DisconnectPacket`
- **Sender:** **Bidirectional** (Client $\leftrightarrow$ Server).
- **Trigger:**
  - **Client $\rightarrow$ Server:** Dispatched when the player leaves the server, Minecraft closes, or the user stops the anticheat.
  - **Server $\rightarrow$ Client:** Server sends disconnect with `REASON_SERVER_TERMINATE` to instruct the client to immediately kill Minecraft and terminate.

| Field | Number | Wire Type | Proto Type | Description |
|:---|:---|:---|:---|:---|
| `reason` | 1 | Varint (0) | `DisconnectReason` (enum / uint32) | Integral disconnect reason code |
| `player` | 2 | Length-delimited (2) | `string` | Associated Xbox Gamertag |
| `timestamp` | 3 | Varint (0) | `uint64` | Unix epoch timestamp in milliseconds |

#### Disconnect Reason Codes (`DisconnectReason`):
- `0`: `REASON_UNKNOWN`
- `1`: `REASON_CLIENT_STOP` (Player left server / closed anticheat)
- `2`: `REASON_GAME_EXIT` (Minecraft process closed)
- `3`: `REASON_SERVER_TERMINATE` (Server commanded termination of Minecraft process)
- `4`: `REASON_VIOLATION_KICK` (Kicked due to cheat violation)

---

## 🔍 Byte-by-Byte Wire Format Example

Example of an encoded `DisconnectPacket` sent from server to client:

```
[Hexadecimal Bytes]:
08 04 2a 12 08 03 12 07 53 74 65 76 65 4d 43 18 98 8d c6 9f e2 31
```

**Breakdown:**
- `08 04` $\rightarrow$ Field 1 (`type`), WireType 0 (Varint), Value = 4 (`PACKET_DISCONNECT`).
- `2a 12` $\rightarrow$ Field 5 (`disconnect`), WireType 2 (Length-delimited), Length = 18 bytes (`0x12`).
  - `08 03` $\rightarrow$ Sub-field 1 (`reason`), WireType 0 (Varint), Value = 3 (`REASON_SERVER_TERMINATE`).
  - `12 07 53 74 65 76 65 4d 43` $\rightarrow$ Sub-field 2 (`player`), WireType 2, Length = 7, String `"SteveMC"`.
  - `18 98 8d c6 9f e2 31` $\rightarrow$ Sub-field 3 (`timestamp`), WireType 0 (Varint), Value = `1710000015000` ms.

---

## 📄 Protobuf Schema (`proto/echidna.proto`)

```protobuf
syntax = "proto3";

package echidna.protocol;

enum PacketType {
    PACKET_UNKNOWN = 0;
    PACKET_CLIENT_CREATION = 1;
    PACKET_VIOLATION_FLAG = 2;
    PACKET_CLIENT_XBOX_SWITCH = 3;
    PACKET_DISCONNECT = 4;
    PACKET_HEARTBEAT = 5;
}

enum DisconnectReason {
    REASON_UNKNOWN = 0;
    REASON_CLIENT_STOP = 1;
    REASON_GAME_EXIT = 2;
    REASON_SERVER_TERMINATE = 3;
    REASON_VIOLATION_KICK = 4;
}

message ClientCreationPacket {
    string player = 1;
    string client_version = 2;
    string os_info = 3;
    uint32 minecraft_pid = 4;
    uint64 timestamp = 5;
    string hardware_id = 6;
}

message ViolationFlagPacket {
    string flag_code = 1;
    string details = 2;
    string player = 3;
    uint32 process_id = 4;
    uint64 timestamp = 5;
    string extra_data = 6;
}

message ClientXboxSwitchPacket {
    string old_player = 1;
    string new_player = 2;
    uint64 timestamp = 3;
}

message DisconnectPacket {
    DisconnectReason reason = 1;
    string player = 2;
    uint64 timestamp = 3;
}

message HeartbeatPacket {
    string player = 1;
    uint64 timestamp = 2;
    uint32 tick = 3;
}

message EchidnaPacket {
    PacketType type = 1;
    oneof payload {
        ClientCreationPacket client_creation = 2;
        ViolationFlagPacket violation_flag = 3;
        ClientXboxSwitchPacket xbox_switch = 4;
        DisconnectPacket disconnect = 5;
        HeartbeatPacket heartbeat = 6;
    }
}
```

---

## 💻 Sample Python Server Implementation

```python
import socket

# Generate classes with: protoc --python_out=. proto/echidna.proto
import proto.echidna_pb2 as proto

UDP_IP = "127.0.0.1"
UDP_PORT = 19133

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind((UDP_IP, UDP_PORT))

print(f"[Server] Echidna Server listening on {UDP_IP}:{UDP_PORT}...")

while True:
    data, addr = sock.recvfrom(65536)
    packet = proto.EchidnaPacket()
    packet.ParseFromString(data)

    print(f"\n[Server] Received packet from {addr} (Type: {packet.type})")

    if packet.type == proto.PACKET_CLIENT_CREATION:
        p = packet.client_creation
        print(f"  -> Player: {p.player} joined! | Version: {p.client_version} | PID: {p.minecraft_pid}")
    
    elif packet.type == proto.PACKET_VIOLATION_FLAG:
        p = packet.violation_flag
        print(f"  -> [ALERT] Flag: {p.flag_code} | Details: {p.details} | PID: {p.process_id}")
        
        # Send kill command to client
        kill_pkt = proto.EchidnaPacket()
        kill_pkt.type = proto.PACKET_DISCONNECT
        kill_pkt.disconnect.reason = proto.REASON_SERVER_TERMINATE
        kill_pkt.disconnect.player = p.player
        sock.sendto(kill_pkt.SerializeToString(), addr)
        print("  -> Sent terminate order to client.")

    elif packet.type == proto.PACKET_CLIENT_XBOX_SWITCH:
        p = packet.xbox_switch
        print(f"  -> Account switch: {p.old_player} -> {p.new_player}")

    elif packet.type == proto.PACKET_DISCONNECT:
        p = packet.disconnect
        print(f"  -> Disconnect: {p.player} (Reason: {p.reason})")
```

---

## 🔨 Build Instructions

### MSVC (Visual Studio Developer Command Prompt)
```cmd
cl /std:c++17 /EHsc /utf-8 /I include main.cpp src/*.cpp src/detections/*.cpp /Fe:EchidnaAnticheat.exe /link ws2_32.lib Advapi32.lib Iphlpapi.lib
```

### CMake
```bash
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

### GCC / MinGW
```bash
g++ -std=c++17 main.cpp src/*.cpp src/detections/*.cpp -I include -o EchidnaAnticheat.exe -lws2_32 -ladvapi32 -liphlpapi
```
