#include "SpeedFan.h"
#include "Installed.h"
#include "Net.h"
#include "StrUtil.h"

#include <tlhelp32.h>

namespace tlr {

namespace {

#pragma pack(push, 1)
struct SFMemory {
    WORD version;
    WORD flags;
    int memSize;
    int handle;
    WORD numTemps;
    WORD numFans;
    WORD numVolts;
    int temps[32];
    int fans[32];
    int volts[32];
};
#pragma pack(pop)

DWORD findSpeedFanPid()
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(pe);
    DWORD pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, L"speedfan.exe") == 0) { pid = pe.th32ProcessID; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

} // namespace

SpeedFanReader::SpeedFanReader() : lastStartMs_(0), missingLogged_(false) {}

bool SpeedFanReader::read(int& tenthsC)
{
    HANDLE map = OpenFileMappingW(FILE_MAP_READ, FALSE, L"SFSharedMemory_ALM");
    if (!map) return false;
    const SFMemory* m = (const SFMemory*)MapViewOfFile(map, FILE_MAP_READ, 0, 0, sizeof(SFMemory));
    bool found = false;
    if (m) {
        if (m->version == 1) {
            int n = m->numTemps < 32 ? m->numTemps : 32;
            int best = 0;
            for (int i = 0; i < n; ++i) {
                int t = m->temps[i];            // hundredths of a degree
                // 0 C or less is an absent sensor, 150 C or more a placeholder.
                if (t > 0 && t < 15000 && (!found || t > best)) { best = t; found = true; }
            }
            if (found) tenthsC = best / 10;
        }
        UnmapViewOfFile(m);
    }
    CloseHandle(map);
    return found;
}

std::string SpeedFanReader::startIfNeeded()
{
    if (findSpeedFanPid()) return std::string();
    unsigned long long now = tickMs();
    if (lastStartMs_ && now - lastStartMs_ < 10 * 60 * 1000) return std::string();
    lastStartMs_ = now;
    std::wstring exe = programFilesFile(L"SpeedFan\\speedfan.exe");
    if (exe.empty()) {
        if (missingLogged_) return std::string();
        missingLogged_ = true;
        return "CPU temperature: no ACPI thermal zone reports a value and SpeedFan is not installed (Program Files\\SpeedFan\\speedfan.exe), sending n/a";
    }
    std::wstring dir = exe.substr(0, exe.rfind(L'\\'));
    std::wstring cmd = L"\"" + exe + L"\"";
    std::vector<wchar_t> cmdBuf(cmd.begin(), cmd.end());
    cmdBuf.push_back(0);
    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(exe.c_str(), &cmdBuf[0], NULL, NULL, FALSE, 0, NULL, dir.c_str(), &si, &pi))
        return "SpeedFan could not be started from " + narrow(exe) + ": " + lastErrorText((int)GetLastError());
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return "SpeedFan started from " + narrow(exe) + " for the CPU temperature; its readings follow once it has scanned the sensors";
}

} // namespace tlr
