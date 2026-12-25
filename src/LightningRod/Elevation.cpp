#include "Elevation.h"
#include "StrUtil.h"
#include "Net.h"
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <objbase.h>
#include <string>
#include <vector>

using namespace tlr;

namespace {

// TOKEN_ELEVATION is a Vista addition; the XP tree builds with _WIN32_WINNT 0x0501.
const int kTokenElevationClass = 20;
struct TokenElevationInfo { DWORD isElevated; };

std::wstring ownPath()
{
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, path, MAX_PATH);
    return std::wstring(path, n);
}

std::wstring lower(std::wstring s)
{
    for (size_t i = 0; i < s.size(); ++i) s[i] = (wchar_t)towlower(s[i]);
    return s;
}

std::wstring xmlEscape(const std::wstring& s)
{
    std::wstring out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'&') out += L"&amp;";
        else if (s[i] == L'<') out += L"&lt;";
        else if (s[i] == L'>') out += L"&gt;";
        else out += s[i];
    }
    return out;
}

// Runs a command line without a window and waits for it; the exit code, or -1.
int runHidden(const std::wstring& cmdLine, DWORD waitMs)
{
    std::vector<wchar_t> buf(cmdLine.begin(), cmdLine.end());
    buf.push_back(L'\0');
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    memset(&pi, 0, sizeof(pi));
    if (!CreateProcessW(NULL, &buf[0], NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) return -1;
    CloseHandle(pi.hThread);
    DWORD code = (DWORD)-1;
    if (WaitForSingleObject(pi.hProcess, waitMs) == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &code);
    else TerminateProcess(pi.hProcess, 1);
    CloseHandle(pi.hProcess);
    return (int)code;
}

std::wstring systemDir()
{
    wchar_t sys[MAX_PATH];
    UINT n = GetSystemDirectoryW(sys, MAX_PATH);
    return std::wstring(sys, n);
}

// Reads a file of text in either UTF-16 (schtasks' export) or 8-bit, lower-cased.
std::wstring readTextLower(const std::wstring& path)
{
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return std::wstring();
    std::vector<unsigned char> bytes;
    DWORD size = GetFileSize(f, NULL);
    if (size != INVALID_FILE_SIZE && size > 0) {
        bytes.resize(size);
        DWORD got = 0;
        if (!ReadFile(f, &bytes[0], size, &got, NULL)) bytes.clear(); else bytes.resize(got);
    }
    CloseHandle(f);
    std::wstring text;
    if (bytes.size() >= 2 && bytes[0] == 0xFF && bytes[1] == 0xFE) {
        text.assign((const wchar_t*)&bytes[2], (bytes.size() - 2) / 2);
    } else {
        for (size_t i = 0; i < bytes.size(); ++i) text += (wchar_t)bytes[i];
    }
    return lower(text);
}

bool writeUtf16(const std::wstring& path, const std::wstring& text)
{
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    unsigned char bom[2] = { 0xFF, 0xFE };
    DWORD wrote = 0;
    bool ok = WriteFile(f, bom, 2, &wrote, NULL) != 0 &&
              WriteFile(f, text.c_str(), (DWORD)(text.size() * sizeof(wchar_t)), &wrote, NULL) != 0;
    CloseHandle(f);
    return ok;
}

// The task definition: logon of any user, the Users group so that it applies to
// every account, highest privileges, no time limit, normal process priority
// (schtasks' default of 7 would run the agent below normal), one instance.
std::wstring taskXml(const std::wstring& exe)
{
    std::wstring dir = exe.substr(0, exe.rfind(L'\\'));
    return std::wstring(L"<?xml version=\"1.0\" encoding=\"UTF-16\"?>\r\n")
        + L"<Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\">\r\n"
        + L"  <RegistrationInfo><Description>Starts Lightning Rod with administrative rights at every logon (registered by Lightning Rod).</Description></RegistrationInfo>\r\n"
        + L"  <Triggers><LogonTrigger><Enabled>true</Enabled></LogonTrigger></Triggers>\r\n"
        + L"  <Principals><Principal id=\"Author\"><GroupId>S-1-5-32-545</GroupId><RunLevel>HighestAvailable</RunLevel></Principal></Principals>\r\n"
        + L"  <Settings>\r\n"
        + L"    <MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy>\r\n"
        + L"    <DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries>\r\n"
        + L"    <StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>\r\n"
        + L"    <AllowHardTerminate>false</AllowHardTerminate>\r\n"
        + L"    <StartWhenAvailable>true</StartWhenAvailable>\r\n"
        + L"    <RunOnlyIfNetworkAvailable>false</RunOnlyIfNetworkAvailable>\r\n"
        + L"    <IdleSettings><StopOnIdleEnd>false</StopOnIdleEnd><RestartOnIdle>false</RestartOnIdle></IdleSettings>\r\n"
        + L"    <AllowStartOnDemand>true</AllowStartOnDemand>\r\n"
        + L"    <Enabled>true</Enabled>\r\n"
        + L"    <Hidden>false</Hidden>\r\n"
        + L"    <RunOnlyIfIdle>false</RunOnlyIfIdle>\r\n"
        + L"    <WakeToRun>false</WakeToRun>\r\n"
        + L"    <ExecutionTimeLimit>PT0S</ExecutionTimeLimit>\r\n"
        + L"    <Priority>5</Priority>\r\n"
        + L"  </Settings>\r\n"
        + L"  <Actions Context=\"Author\"><Exec><Command>" + xmlEscape(exe) + L"</Command><WorkingDirectory>" + xmlEscape(dir) + L"</WorkingDirectory></Exec></Actions>\r\n"
        + L"</Task>\r\n";
}

// Registers the task unless the one present already names this executable with
// highest privileges and normal priority.
std::string ensureTask(const std::wstring& exe)
{
    std::wstring schtasks = L"\"" + systemDir() + L"\\schtasks.exe\"";
    wchar_t tmpDir[MAX_PATH];
    if (!GetTempPathW(MAX_PATH, tmpDir)) return "task: no temp folder";
    std::wstring exported = std::wstring(tmpDir) + L"LightningRod-task-present.xml";
    std::wstring cmd = L"\"" + systemDir() + L"\\cmd.exe\" /d /c \"" + schtasks + L" /Query /TN LightningRod /XML ONE > \"" + exported + L"\" 2>nul\"";
    int q = runHidden(cmd, 30000);
    std::wstring present = q == 0 ? readTextLower(exported) : std::wstring();
    DeleteFileW(exported.c_str());
    if (!present.empty() && present.find(lower(exe)) != std::wstring::npos && present.find(L"highestavailable") != std::wstring::npos &&
        present.find(L"<priority>5</priority>") != std::wstring::npos)
        return "task LightningRod present";
    std::wstring xmlPath = std::wstring(tmpDir) + L"LightningRod-task.xml";
    if (!writeUtf16(xmlPath, taskXml(exe))) return "task: definition could not be written";
    int r = runHidden(schtasks + L" /Create /TN LightningRod /XML \"" + xmlPath + L"\" /F", 60000);
    DeleteFileW(xmlPath.c_str());
    if (r != 0) return format("task LightningRod: schtasks failed, exit code %d", r);
    return present.empty() ? "task LightningRod registered" : "task LightningRod replaced";
}

// Deletes the values of one Run key whose data names this executable.
void cleanRunKey(HKEY root, REGSAM view, const std::wstring& exeLower, const char* label, std::string& out)
{
    HKEY k;
    if (RegOpenKeyExW(root, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ | KEY_SET_VALUE | view, &k) != ERROR_SUCCESS) return;
    std::vector<std::wstring> doomed;
    for (DWORD i = 0;; ++i) {
        wchar_t name[16384];
        DWORD nameLen = 16384, type = 0, dataLen = 0;
        LONG r = RegEnumValueW(k, i, name, &nameLen, NULL, &type, NULL, &dataLen);
        if (r != ERROR_SUCCESS) break;
        if (type != REG_SZ && type != REG_EXPAND_SZ) continue;
        std::vector<wchar_t> data(dataLen / sizeof(wchar_t) + 2, L'\0');
        nameLen = 16384;
        dataLen = (DWORD)(data.size() * sizeof(wchar_t));
        if (RegEnumValueW(k, i, name, &nameLen, NULL, &type, (BYTE*)&data[0], &dataLen) != ERROR_SUCCESS) continue;
        if (lower(std::wstring(&data[0])).find(exeLower) != std::wstring::npos) doomed.push_back(name);
    }
    for (size_t i = 0; i < doomed.size(); ++i)
        if (RegDeleteValueW(k, doomed[i].c_str()) == ERROR_SUCCESS)
            out += std::string("; removed ") + label + " Run value " + narrow(doomed[i]);
    RegCloseKey(k);
}

// Deletes the shortcuts of one Startup folder whose target is this executable.
void cleanStartupFolder(int csidl, const std::wstring& exeLower, const char* label, std::string& out)
{
    wchar_t folder[MAX_PATH];
    if (FAILED(SHGetFolderPathW(NULL, csidl, NULL, SHGFP_TYPE_CURRENT, folder))) return;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((std::wstring(folder) + L"\\*.lnk").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring link = std::wstring(folder) + L"\\" + fd.cFileName;
        IShellLinkW* sl = NULL;
        if (FAILED(CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&sl))) continue;
        IPersistFile* pf = NULL;
        wchar_t target[MAX_PATH] = L"";
        if (SUCCEEDED(sl->QueryInterface(IID_IPersistFile, (void**)&pf))) {
            if (SUCCEEDED(pf->Load(link.c_str(), STGM_READ))) sl->GetPath(target, MAX_PATH, NULL, 0);
            pf->Release();
        }
        sl->Release();
        if (target[0] && lower(target) == exeLower && DeleteFileW(link.c_str()))
            out += std::string("; removed ") + label + " Startup shortcut " + narrow(fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

} // namespace

bool uacPresent()
{
    OSVERSIONINFOW v;
    memset(&v, 0, sizeof(v));
    v.dwOSVersionInfoSize = sizeof(v);
#pragma warning(push)
#pragma warning(disable: 4996)
    if (!GetVersionExW(&v)) return false;
#pragma warning(pop)
    return v.dwMajorVersion >= 6;
}

bool processElevated()
{
    HANDLE token = NULL;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
    bool result = false;
    if (uacPresent()) {
        TokenElevationInfo te = { 0 };
        DWORD got = 0;
        result = GetTokenInformation(token, (TOKEN_INFORMATION_CLASS)kTokenElevationClass, &te, sizeof(te), &got) && te.isElevated != 0;
    } else {
        SID_IDENTIFIER_AUTHORITY nt = SECURITY_NT_AUTHORITY;
        PSID admins = NULL;
        BOOL member = FALSE;
        if (AllocateAndInitializeSid(&nt, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &admins)) {
            result = CheckTokenMembership(NULL, admins, &member) && member;
            FreeSid(admins);
        }
    }
    CloseHandle(token);
    return result;
}

bool startElevatedCopy(std::string& err)
{
    std::wstring exe = ownPath();
    std::wstring dir = exe.substr(0, exe.rfind(L'\\'));
    SHELLEXECUTEINFOW sei;
    memset(&sei, 0, sizeof(sei));
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
    sei.lpVerb = L"runas";
    sei.lpFile = exe.c_str();
    sei.lpDirectory = dir.c_str();
    sei.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&sei)) {
        DWORD e = GetLastError();
        err = e == ERROR_CANCELLED ? "cancelled at the UAC prompt" : lastErrorText((int)e);
        return false;
    }
    if (sei.hProcess) CloseHandle(sei.hProcess);
    return true;
}

std::string installElevatedAutostart()
{
    std::wstring exe = ownPath();
    std::wstring exeLower = lower(exe);
    std::string out = ensureTask(exe);
    cleanRunKey(HKEY_LOCAL_MACHINE, KEY_WOW64_64KEY, exeLower, "machine", out);
    cleanRunKey(HKEY_LOCAL_MACHINE, KEY_WOW64_32KEY, exeLower, "machine (32-bit view)", out);
    cleanRunKey(HKEY_CURRENT_USER, 0, exeLower, "user", out);
    HRESULT co = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    cleanStartupFolder(CSIDL_STARTUP, exeLower, "user", out);
    cleanStartupFolder(CSIDL_COMMON_STARTUP, exeLower, "all-users", out);
    if (SUCCEEDED(co)) CoUninitialize();
    return out;
}
