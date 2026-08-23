#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <windows.h>

#include <set>
#include <string>

namespace echidna {

class MinecraftProcess {
public:
    static DWORD findProcessId();

    static HANDLE openProcess(DWORD processId, DWORD desiredAccess = PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE);

    static bool isProcessRunning(HANDLE processHandle);

    static bool killProcess(DWORD processId);

    static std::set<std::string> getLoadedDlls(DWORD processId);
};

} // namespace echidna