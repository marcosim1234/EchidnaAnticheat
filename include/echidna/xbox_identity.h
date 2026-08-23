#pragma once

#include <cstdint>
#include <string>

namespace echidna {

std::string getXboxUsername();
std::string getHardwareId();
std::string getOSInfo();
uint64_t getCurrentTimestampMs();

} // namespace echidna