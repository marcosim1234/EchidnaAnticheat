#include "echidna/xbox_identity.h"

#include <windows.h>

#include <cstring>

namespace echidna {

std::string getXboxUsername() {
    HKEY hKey;
    char username[256] = {};
    DWORD size = sizeof(username);

    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\XboxLive", 0,
                      KEY_READ, &hKey) == ERROR_SUCCESS) {
        RegQueryValueExA(hKey, "Gamertag", nullptr, nullptr,
                         reinterpret_cast<LPBYTE>(username), &size);
        RegCloseKey(hKey);
    }

    if (std::strlen(username) == 0) {
        return "Desconocido";
    }

    return username;
}

}