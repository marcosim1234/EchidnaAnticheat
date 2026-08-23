#define WIN32_LEAN_AND_MEAN

#include "echidna/minecraft_process.h"

#include <tlhelp32.h>

#include <cctype>
#include <cwchar>

namespace echidna {

DWORD MinecraftProcess::findProcessId() const {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }

    PROCESSENTRY32W processEntry{};
    processEntry.dwSize = sizeof(processEntry);
    if (Process32FirstW(snapshot, &processEntry)) {
        do {
            if (std::wcscmp(processEntry.szExeFile, L"Minecraft.Windows.exe") == 0) {
                CloseHandle(snapshot);
                return processEntry.th32ProcessID;
            }
        } while (Process32NextW(snapshot, &processEntry));
    }

    CloseHandle(snapshot);
    return 0;
}

std::set<std::string> MinecraftProcess::getLoadedDlls(DWORD processId) const {
    std::set<std::string> dlls;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, processId);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return dlls;
    }

    MODULEENTRY32W moduleEntry{};
    moduleEntry.dwSize = sizeof(moduleEntry);
    if (Module32FirstW(snapshot, &moduleEntry)) {
        do {
            char moduleName[256] = {};
            WideCharToMultiByte(CP_UTF8, 0, moduleEntry.szModule, -1,
                                moduleName, sizeof(moduleName), nullptr, nullptr);

            std::string normalizedName = moduleName;
            for (char& character : normalizedName) {
                character = static_cast<char>(std::tolower(
                    static_cast<unsigned char>(character)));
            }
            dlls.insert(normalizedName);
        } while (Module32NextW(snapshot, &moduleEntry));
    }

    CloseHandle(snapshot);
    return dlls;
}

}