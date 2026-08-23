#define WIN32_LEAN_AND_MEAN
#include "echidna/minecraft_process.h"

#include <tlhelp32.h>

#include <algorithm>
#include <cctype>
#include <cwchar>

#include "echidna/config.h"

namespace echidna {

DWORD MinecraftProcess::findProcessId() {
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

HANDLE MinecraftProcess::openProcess(DWORD processId, DWORD desiredAccess) {
    if (processId == 0) return nullptr;
    return OpenProcess(desiredAccess, FALSE, processId);
}

bool MinecraftProcess::isProcessRunning(HANDLE processHandle) {
    if (!processHandle || processHandle == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD exitCode = 0;
    if (GetExitCodeProcess(processHandle, &exitCode)) {
        return (exitCode == STILL_ACTIVE);
    }
    return false;
}

bool MinecraftProcess::killProcess(DWORD processId) {
    if (processId == 0) return false;

    HANDLE processHandle = OpenProcess(PROCESS_TERMINATE, FALSE, processId);
    if (!processHandle || processHandle == INVALID_HANDLE_VALUE) {
        return false;
    }

    BOOL result = TerminateProcess(processHandle, 1);
    CloseHandle(processHandle);
    return result == TRUE;
}

std::set<std::string> MinecraftProcess::getLoadedDlls(DWORD processId) {
    std::set<std::string> dlls;
    if (processId == 0) {
        return dlls;
    }

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return dlls;
    }

    MODULEENTRY32W moduleEntry{};
    moduleEntry.dwSize = sizeof(moduleEntry);
    if (Module32FirstW(snapshot, &moduleEntry)) {
        do {
            char moduleName[256] = {};
            int len = WideCharToMultiByte(CP_UTF8, 0, moduleEntry.szModule, -1,
                                          moduleName, sizeof(moduleName), nullptr, nullptr);
            if (len > 0) {
                std::string normalizedName(moduleName);
                std::transform(normalizedName.begin(), normalizedName.end(), normalizedName.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                dlls.insert(std::move(normalizedName));
            }
        } while (Module32NextW(snapshot, &moduleEntry));
    }

    CloseHandle(snapshot);
    return dlls;
}

} // namespace echidna