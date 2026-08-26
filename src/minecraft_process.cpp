#define WIN32_LEAN_AND_MEAN
#include "echidna/minecraft_process.h"

#include <iphlpapi.h>
#include <tlhelp32.h>
#include <ws2tcpip.h>

#include <algorithm>
#include <cctype>
#include <cwchar>
#include <vector>

#include "echidna/config.h"

#pragma comment(lib, "iphlpapi.lib")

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

bool MinecraftProcess::isSystemOrGameDll(const std::string& fullPath) {
    if (fullPath.empty()) {
        return false;
    }

    std::string lowerPath = fullPath;
    std::transform(lowerPath.begin(), lowerPath.end(), lowerPath.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    char winDir[MAX_PATH] = {};
    GetWindowsDirectoryA(winDir, MAX_PATH);
    std::string winPath = winDir;
    std::transform(winPath.begin(), winPath.end(), winPath.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (!winPath.empty() && lowerPath.find(winPath) == 0) {
        return true;
    }

    if (lowerPath.find("program files\\windowsapps\\") != std::string::npos ||
        lowerPath.find("program files (x86)\\windowsapps\\") != std::string::npos) {
        return true;
    }

    if (lowerPath.find("system32\\driverstore\\") != std::string::npos) {
        return true;
    }

    return false;
}

bool MinecraftProcess::hasActiveServerConnection(DWORD processId) {
    if (processId == 0) return false;

    DWORD size = 0;
    GetExtendedUdpTable(nullptr, &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0);
    if (size == 0) return false;

    std::vector<BYTE> buffer(size);
    if (GetExtendedUdpTable(buffer.data(), &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0) != NO_ERROR) {
        return false;
    }

    auto* pTable = reinterpret_cast<MIB_UDPTABLE_OWNER_PID*>(buffer.data());
    DWORD mcUdpCount = 0;
    bool hasInterfaceBoundSocket = false;

    for (DWORD i = 0; i < pTable->dwNumEntries; ++i) {
        if (pTable->table[i].dwOwningPid == processId) {
            mcUdpCount++;
            DWORD localAddr = pTable->table[i].dwLocalAddr;
            if (localAddr != INADDR_ANY && localAddr != 0x0100007F) {
                hasInterfaceBoundSocket = true;
            }
        }
    }

    if (hasInterfaceBoundSocket || mcUdpCount >= 4) {
        return true;
    }

    return false;
}

bool MinecraftProcess::killProcess(DWORD processId) const {
    if (processId == 0) return false;

    HANDLE processHandle = OpenProcess(PROCESS_TERMINATE, FALSE, processId);
    if (!processHandle || processHandle == INVALID_HANDLE_VALUE) {
        return false;
    }

    BOOL result = TerminateProcess(processHandle, 1);
    CloseHandle(processHandle);
    return result == TRUE;
}

std::vector<ModuleInfo> MinecraftProcess::getLoadedModules(DWORD processId) {
    std::vector<ModuleInfo> modules;
    if (processId == 0) {
        return modules;
    }

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return modules;
    }

    MODULEENTRY32W moduleEntry{};
    moduleEntry.dwSize = sizeof(moduleEntry);
    if (Module32FirstW(snapshot, &moduleEntry)) {
        do {
            char moduleName[MAX_PATH] = {};
            WideCharToMultiByte(CP_UTF8, 0, moduleEntry.szModule, -1,
                                moduleName, sizeof(moduleName), nullptr, nullptr);

            char modulePath[MAX_PATH] = {};
            WideCharToMultiByte(CP_UTF8, 0, moduleEntry.szExePath, -1,
                                modulePath, sizeof(modulePath), nullptr, nullptr);

            std::string nameStr = moduleName;
            std::string pathStr = modulePath;

            std::transform(nameStr.begin(), nameStr.end(), nameStr.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

            ModuleInfo info;
            info.name = nameStr;
            info.path = pathStr;
            info.isSystem = isSystemOrGameDll(pathStr);

            modules.push_back(std::move(info));
        } while (Module32NextW(snapshot, &moduleEntry));
    }

    CloseHandle(snapshot);
    return modules;
}

} // namespace echidna