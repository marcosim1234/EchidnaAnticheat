#pragma once

#include <set>
#include <string>

#include <windows.h>

namespace echidna {

class MinecraftProcess {
public:
    DWORD findProcessId() const;
    std::set<std::string> getLoadedDlls(DWORD processId) const;
};

}