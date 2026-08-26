#pragma once

namespace echidna {

inline constexpr int kServerPort = 19133;
inline constexpr char kDefaultServerIp[] = "127.0.0.1";
inline constexpr char kClientVersion[] = "1.0.0";
inline constexpr char kMinecraftExecutable[] = "Minecraft.Windows.exe";

inline constexpr int kHeartbeatIntervalTicks = 2;
inline constexpr int kCheckIntervalMs = 2000;
inline constexpr int kInitialLoadWaitSec = 8;

} // namespace echidna