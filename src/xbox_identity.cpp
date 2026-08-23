#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <windows.h>

#include "echidna/xbox_identity.h"

#include <chrono>
#include <cstring>
#include <sstream>

namespace echidna {

std::string getXboxUsername() {
    HKEY hKey = nullptr;
    char username[256] = {};
    DWORD size = sizeof(username);

    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\XboxLive", 0,
                      KEY_READ, &hKey) == ERROR_SUCCESS) {
        RegQueryValueExA(hKey, "Gamertag", nullptr, nullptr,
                         reinterpret_cast<LPBYTE>(username), &size);
        RegCloseKey(hKey);
    }

    if (std::strlen(username) == 0) {
        return "Unknown";
    }

    return username;
}

std::string getHardwareId() {
    HKEY hKey = nullptr;
    char guid[128] = {};
    DWORD size = sizeof(guid);

    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Cryptography", 0,
                      KEY_READ | KEY_WOW64_64KEY, &hKey) == ERROR_SUCCESS) {
        RegQueryValueExA(hKey, "MachineGuid", nullptr, nullptr,
                         reinterpret_cast<LPBYTE>(guid), &size);
        RegCloseKey(hKey);
    }

    if (std::strlen(guid) > 0) {
        return guid;
    }

    DWORD serialNumber = 0;
    if (GetVolumeInformationA("C:\\", nullptr, 0, &serialNumber, nullptr, nullptr, nullptr, 0)) {
        std::stringstream ss;
        ss << std::hex << serialNumber;
        return ss.str();
    }

    return "UNKNOWN_HWID";
}

std::string getOSInfo() {
    return "Windows x64";
}

uint64_t getCurrentTimestampMs() {
    return static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch())
            .count());
}

} // namespace echidna