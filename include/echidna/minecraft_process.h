#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <windows.h>

#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace echidna {

struct ModuleInfo {
    std::string name;
    std::string path;
    bool isSystem = false;
    uint64_t fileSize = 0;
};

class MinecraftProcess {
public:
    static DWORD findProcessId();
    static HANDLE openProcess(DWORD processId, DWORD desiredAccess = PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE);
    static bool isProcessRunning(HANDLE processHandle);
    static bool hasActiveServerConnection(DWORD processId);
    static bool isSystemOrGameDll(const std::string& fullPath);
    bool killProcess(DWORD processId) const;
    static std::vector<ModuleInfo> getLoadedModules(DWORD processId);
};

} // namespace echidna