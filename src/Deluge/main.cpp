// Deluge: assembles one frame sequence and one audio file into an MP4 with
// ffmpeg, as the farm's deluge batch file did, with every parameter of that
// batch editable in its window. Started on a node from Lightning Rod
// (Control > Node Control > Utilities > Start Deluge); it lives beside
// LightningRod.exe and keeps its values in deluge.settings.txt there.
//
// Run executes the assembled command through cmd.exe in the chosen folder,
// with the shell's and ffmpeg's output captured into a run-log window that
// stays until the user closes it. A run that ends with exit code 0 offers to
// open the Spatial Media Metadata Injector on the result.
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <cstdio>
#include <cwchar>
#include "resource.h"
#include "../common/Version.h"

namespace {

enum FieldKind { KindText, KindFile, KindFolder, KindCheck };
struct Field { int id; int browseId; const wchar_t* key; const wchar_t* def; FieldKind kind; };

enum { F_FOLDER, F_FFMPEG, F_PREFIX, F_AUDIO, F_OUT, F_INJECTOR, F_INFPS, F_OUTFPS, F_VCODEC, F_PRESET, F_CRF, F_PROFILE, F_TAG, F_MAXRATE, F_BUFSIZE, F_KEYINT, F_MINKEYINT, F_BFRAMES, F_PRIM, F_TRC, F_MATRIX, F_RANGE, F_SMATRIX, F_SRANGE, F_SFLAGS, F_PIXFMT, F_CSPACE, F_CPRIM, F_CTRC, F_CRANGE, F_LOOP, F_LI, F_LTP, F_LRA, F_VOLUME, F_ARATE, F_PANLAYOUT, F_C0, F_C1, F_C2, F_C3, F_ACODEC, F_ABITRATE, F_SHORTEST, F_FASTSTART, F_COUNT };

const Field kFields[F_COUNT] = {
    { IDC_F_FOLDER, IDC_B_FOLDER, L"folder", L"", KindFolder },
    { IDC_F_FFMPEG, IDC_B_FFMPEG, L"ffmpeg", L"", KindFile },
    { IDC_F_PREFIX, 0, L"prefix", L"frame", KindText },
    { IDC_F_AUDIO, IDC_B_AUDIO, L"audio", L"default.wav", KindFile },
    { IDC_F_OUT, IDC_B_OUT, L"out", L"deluge-output.mp4", KindFile },
    { IDC_F_INJECTOR, IDC_B_INJECTOR, L"injector", L"", KindFile },
    { IDC_F_INFPS, 0, L"in_fps", L"60", KindText },
    { IDC_F_OUTFPS, 0, L"out_fps", L"60", KindText },
    { IDC_F_VCODEC, 0, L"vcodec", L"libx265", KindText },
    { IDC_F_PRESET, 0, L"preset", L"medium", KindText },
    { IDC_F_CRF, 0, L"crf", L"12", KindText },
    { IDC_F_PROFILE, 0, L"profile", L"main10", KindText },
    { IDC_F_TAG, 0, L"tag", L"hvc1", KindText },
    { IDC_F_MAXRATE, 0, L"vbv_maxrate", L"100000", KindText },
    { IDC_F_BUFSIZE, 0, L"vbv_bufsize", L"200000", KindText },
    { IDC_F_KEYINT, 0, L"keyint", L"30", KindText },
    { IDC_F_MINKEYINT, 0, L"min_keyint", L"30", KindText },
    { IDC_F_BFRAMES, 0, L"bframes", L"2", KindText },
    { IDC_F_PRIM, 0, L"colorprim", L"bt709", KindText },
    { IDC_F_TRC, 0, L"transfer", L"bt709", KindText },
    { IDC_F_MATRIX, 0, L"colormatrix", L"bt709", KindText },
    { IDC_F_RANGE, 0, L"range", L"limited", KindText },
    { IDC_F_SMATRIX, 0, L"scale_matrix", L"bt709", KindText },
    { IDC_F_SRANGE, 0, L"scale_range", L"tv", KindText },
    { IDC_F_SFLAGS, 0, L"scale_flags", L"spline+accurate_rnd+full_chroma_int", KindText },
    { IDC_F_PIXFMT, 0, L"pix_fmt", L"yuv420p10le", KindText },
    { IDC_F_CSPACE, 0, L"colorspace", L"bt709", KindText },
    { IDC_F_CPRIM, 0, L"color_primaries", L"bt709", KindText },
    { IDC_F_CTRC, 0, L"color_trc", L"bt709", KindText },
    { IDC_F_CRANGE, 0, L"color_range", L"tv", KindText },
    { IDC_F_LOOP, 0, L"loop_audio", L"1", KindCheck },
    { IDC_F_LI, 0, L"loudnorm_i", L"-16", KindText },
    { IDC_F_LTP, 0, L"loudnorm_tp", L"-1.5", KindText },
    { IDC_F_LRA, 0, L"loudnorm_lra", L"11", KindText },
    { IDC_F_VOLUME, 0, L"volume", L"0.85", KindText },
    { IDC_F_ARATE, 0, L"aresample", L"48000", KindText },
    { IDC_F_PANLAYOUT, 0, L"pan_layout", L"4.0", KindText },
    { IDC_F_C0, 0, L"pan_c0", L"c0", KindText },
    { IDC_F_C1, 0, L"pan_c1", L"0*c0", KindText },
    { IDC_F_C2, 0, L"pan_c2", L"0*c0", KindText },
    { IDC_F_C3, 0, L"pan_c3", L"c0", KindText },
    { IDC_F_ACODEC, 0, L"acodec", L"aac", KindText },
    { IDC_F_ABITRATE, 0, L"abitrate", L"512k", KindText },
    { IDC_F_SHORTEST, 0, L"shortest", L"1", KindCheck },
    { IDC_F_FASTSTART, 0, L"faststart", L"1", KindCheck },
};

const wchar_t* const kSettingsName = L"deluge.settings.txt";
const wchar_t* const kFrameSuffix = L"_%04d.bmp";

HINSTANCE g_inst = NULL;
HWND g_main = NULL;
std::wstring g_values[F_COUNT];

// ---------------------------------------------------------------- helpers
std::wstring exeDirectory()
{
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, path, MAX_PATH);
    std::wstring p(path, n);
    size_t slash = p.rfind(L'\\');
    return slash == std::wstring::npos ? L"." : p.substr(0, slash);
}

std::wstring trim(const std::wstring& s)
{
    size_t a = s.find_first_not_of(L" \t\r\n"), b = s.find_last_not_of(L" \t\r\n");
    return a == std::wstring::npos ? std::wstring() : s.substr(a, b - a + 1);
}

std::wstring widen(const std::string& s)
{
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), NULL, 0);
    std::wstring out(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &out[0], n);
    return out;
}

std::string narrow(const std::wstring& s)
{
    if (s.empty()) return std::string();
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), NULL, 0, NULL, NULL);
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), &out[0], n, NULL, NULL);
    return out;
}

bool fileExists(const std::wstring& p) { DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
bool dirExists(const std::wstring& p)  { DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) != 0; }
bool isAbsolute(const std::wstring& p) { return p.size() > 1 && (p[1] == L':' || (p[0] == L'\\' && p[1] == L'\\')); }
std::wstring joinPath(const std::wstring& dir, const std::wstring& name) { return isAbsolute(name) ? name : dir + L"\\" + name; }
std::wstring quoted(const std::wstring& s) { return L"\"" + s + L"\""; }

std::wstring dlgText(HWND dlg, int id)
{
    wchar_t buf[2048];
    GetDlgItemTextW(dlg, id, buf, 2048);
    return trim(buf);
}

// The node's RENDER.BIN folder: render_bin= in Lightning Rod's settings.txt
// beside this executable, else C:\RENDER.BIN.
std::wstring defaultFolder()
{
    std::wstring result = L"C:\\RENDER.BIN";
    FILE* f = _wfopen((exeDirectory() + L"\\settings.txt").c_str(), L"rb");
    if (!f) return result;
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        std::wstring l = trim(widen(line));
        if (l.compare(0, 11, L"render_bin=") == 0 && l.size() > 11) { result = l.substr(11); break; }
    }
    fclose(f);
    return result;
}

std::wstring defaultValue(int i)
{
    if (i == F_FOLDER) return defaultFolder();
    if (i == F_FFMPEG) return exeDirectory() + L"\\ffmpeg.exe";
    if (i == F_INJECTOR) return exeDirectory() + L"\\Spatial Media Metadata Injector.exe";
    return kFields[i].def;
}

// ---------------------------------------------------------------- settings file
void loadSettings()
{
    for (int i = 0; i < F_COUNT; ++i) g_values[i] = defaultValue(i);
    FILE* f = _wfopen((exeDirectory() + L"\\" + kSettingsName).c_str(), L"rb");
    if (!f) return;
    char line[2048];
    while (fgets(line, sizeof(line), f)) {
        std::wstring l = widen(line);
        size_t eq = l.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring key = trim(l.substr(0, eq)), value = trim(l.substr(eq + 1));
        for (int i = 0; i < F_COUNT; ++i) if (key == kFields[i].key) { g_values[i] = value; break; }
    }
    fclose(f);
}

bool saveSettings()
{
    FILE* f = _wfopen((exeDirectory() + L"\\" + kSettingsName).c_str(), L"wb");
    if (!f) return false;
    for (int i = 0; i < F_COUNT; ++i) {
        std::string line = narrow(kFields[i].key) + "=" + narrow(g_values[i]) + "\r\n";
        fwrite(line.data(), 1, line.size(), f);
    }
    fclose(f);
    return true;
}

// ---------------------------------------------------------------- dialog <-> values
void valuesToDialog(HWND dlg)
{
    for (int i = 0; i < F_COUNT; ++i) {
        if (kFields[i].kind == KindCheck) CheckDlgButton(dlg, kFields[i].id, g_values[i] == L"1" ? BST_CHECKED : BST_UNCHECKED);
        else SetDlgItemTextW(dlg, kFields[i].id, g_values[i].c_str());
    }
}

void dialogToValues(HWND dlg)
{
    for (int i = 0; i < F_COUNT; ++i) {
        if (kFields[i].kind == KindCheck) g_values[i] = IsDlgButtonChecked(dlg, kFields[i].id) == BST_CHECKED ? L"1" : L"0";
        else g_values[i] = dlgText(dlg, kFields[i].id);
    }
}

// The frame prefix must be a file name: no path separators or wildcard characters.
std::wstring prefixError(const std::wstring& prefix)
{
    if (prefix.empty()) return L"Enter the frame prefix: the part of the frame names before _0000.bmp.";
    if (prefix.find_first_of(L"\\/:*?\"<>|") != std::wstring::npos)
        return L"The frame prefix is a file name and cannot hold \\ / : * ? \" < > or |.";
    return std::wstring();
}

// The ffmpeg command, exactly as the batch file issued it, from the values.
std::wstring assembleCommand()
{
    std::wstring cmd = quoted(g_values[F_FFMPEG]);
    cmd += L" -framerate " + g_values[F_INFPS] + L" -i " + quoted(g_values[F_PREFIX] + kFrameSuffix);
    if (g_values[F_LOOP] == L"1") cmd += L" -stream_loop -1";
    cmd += L" -i " + quoted(g_values[F_AUDIO]);
    cmd += L" -map 0:v -map 1:a";
    cmd += L" -c:v " + g_values[F_VCODEC] + L" -preset " + g_values[F_PRESET] + L" -crf " + g_values[F_CRF]
         + L" -profile:v " + g_values[F_PROFILE] + L" -tag:v " + g_values[F_TAG] + L" -r " + g_values[F_OUTFPS];
    cmd += L" -x265-params \"vbv-maxrate=" + g_values[F_MAXRATE] + L":vbv-bufsize=" + g_values[F_BUFSIZE]
         + L":keyint=" + g_values[F_KEYINT] + L":min-keyint=" + g_values[F_MINKEYINT] + L":bframes=" + g_values[F_BFRAMES]
         + L":colorprim=" + g_values[F_PRIM] + L":transfer=" + g_values[F_TRC] + L":colormatrix=" + g_values[F_MATRIX]
         + L":range=" + g_values[F_RANGE] + L"\"";
    cmd += L" -vf \"scale=out_color_matrix=" + g_values[F_SMATRIX] + L":out_range=" + g_values[F_SRANGE]
         + L":flags=" + g_values[F_SFLAGS] + L",format=" + g_values[F_PIXFMT] + L"\"";
    cmd += L" -colorspace " + g_values[F_CSPACE] + L" -color_primaries " + g_values[F_CPRIM]
         + L" -color_trc " + g_values[F_CTRC] + L" -color_range " + g_values[F_CRANGE];
    cmd += L" -af \"loudnorm=I=" + g_values[F_LI] + L":TP=" + g_values[F_LTP] + L":LRA=" + g_values[F_LRA]
         + L",volume=" + g_values[F_VOLUME] + L",aresample=" + g_values[F_ARATE]
         + L",pan=" + g_values[F_PANLAYOUT] + L"|c0=" + g_values[F_C0] + L"|c1=" + g_values[F_C1]
         + L"|c2=" + g_values[F_C2] + L"|c3=" + g_values[F_C3] + L"\"";
    cmd += L" -c:a " + g_values[F_ACODEC] + L" -b:a " + g_values[F_ABITRATE];
    if (g_values[F_SHORTEST] == L"1") cmd += L" -shortest";
    if (g_values[F_FASTSTART] == L"1") cmd += L" -movflags +faststart";
    cmd += L" " + quoted(g_values[F_OUT]);
    return cmd;
}

// ---------------------------------------------------------------- browse
void browseFile(HWND dlg, int field)
{
    wchar_t buf[MAX_PATH] = L"";
    std::wstring folder = dlgText(dlg, IDC_F_FOLDER), current = dlgText(dlg, kFields[field].id);
    std::wstring start = joinPath(folder, current);
    if (!current.empty() && isAbsolute(start)) wcsncpy(buf, start.c_str(), MAX_PATH - 1);
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = dlg;
    ofn.lpstrFile = buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrInitialDir = folder.c_str();
    const wchar_t* filter = L"All files\0*.*\0";
    if (field == F_FFMPEG || field == F_INJECTOR) filter = L"Programs (*.exe)\0*.exe\0All files\0*.*\0";
    else if (field == F_AUDIO) filter = L"Audio (*.wav;*.flac;*.mp3;*.m4a;*.aac;*.ogg)\0*.wav;*.flac;*.mp3;*.m4a;*.aac;*.ogg\0All files\0*.*\0";
    else if (field == F_OUT) filter = L"MP4 video (*.mp4)\0*.mp4\0All files\0*.*\0";
    ofn.lpstrFilter = filter;
    ofn.Flags = OFN_EXPLORER | OFN_HIDEREADONLY | OFN_NOCHANGEDIR | (field == F_OUT ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    ofn.lpstrDefExt = field == F_OUT ? L"mp4" : NULL;
    BOOL ok = field == F_OUT ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
    if (!ok) return;
    // A file inside the folder is kept as a bare name, as the batch had it.
    std::wstring chosen = buf;
    if (!folder.empty() && chosen.size() > folder.size() + 1 && _wcsnicmp(chosen.c_str(), folder.c_str(), folder.size()) == 0
        && chosen[folder.size()] == L'\\' && chosen.find(L'\\', folder.size() + 1) == std::wstring::npos)
        chosen = chosen.substr(folder.size() + 1);
    SetDlgItemTextW(dlg, kFields[field].id, chosen.c_str());
}

int CALLBACK browseFolderInit(HWND h, UINT msg, LPARAM, LPARAM data)
{
    if (msg == BFFM_INITIALIZED && data) SendMessageW(h, BFFM_SETSELECTIONW, TRUE, data);
    return 0;
}

void browseFolder(HWND dlg)
{
    std::wstring current = dlgText(dlg, IDC_F_FOLDER);
    BROWSEINFOW bi;
    memset(&bi, 0, sizeof(bi));
    bi.hwndOwner = dlg;
    bi.lpszTitle = L"Folder holding the frames and the audio file; the MP4 is written there.";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    bi.lpfn = browseFolderInit;
    bi.lParam = (LPARAM)current.c_str();
    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return;
    wchar_t path[MAX_PATH];
    if (SHGetPathFromIDListW(pidl, path)) SetDlgItemTextW(dlg, IDC_F_FOLDER, path);
    CoTaskMemFree(pidl);
}

// ---------------------------------------------------------------- run log window
// One window per run: a read-only edit with scroll bars, fed by the reader
// thread through WM_LOG_APPEND and told the exit code through WM_LOG_DONE.
// It stays until the user closes it.
const UINT WM_LOG_APPEND = WM_APP + 1;   // lParam: std::wstring*, deleted by the receiver
const UINT WM_LOG_DONE = WM_APP + 2;     // wParam: exit code
const wchar_t* const kLogClass = L"DelugeRunLog";

struct RunLog {
    HWND window, edit;
    HFONT font;
    std::wstring output;      // the MP4, for the injector offer
    std::wstring injector;
    std::wstring folder;
    bool running;
};

struct RunJob {
    HWND log;
    std::wstring commandLine;   // cmd.exe /c "..."
    std::wstring folder;
};

void logAppend(RunLog* rl, const std::wstring& text)
{
    int len = GetWindowTextLengthW(rl->edit);
    SendMessageW(rl->edit, EM_SETSEL, len, len);
    SendMessageW(rl->edit, EM_REPLACESEL, FALSE, (LPARAM)text.c_str());
    SendMessageW(rl->edit, EM_SCROLLCARET, 0, 0);
}

// Bytes from the pipe. ffmpeg's progress lines end in a bare carriage return,
// which the edit control cannot show, so each becomes a line of its own.
std::wstring logText(const std::string& bytes)
{
    std::string fixed;
    fixed.reserve(bytes.size() + 16);
    for (size_t i = 0; i < bytes.size(); ++i) {
        if (bytes[i] == '\r' && (i + 1 >= bytes.size() || bytes[i + 1] != '\n')) { fixed += "\r\n"; continue; }
        if (bytes[i] == '\n' && (i == 0 || bytes[i - 1] != '\r')) { fixed += "\r\n"; continue; }
        fixed += bytes[i];
    }
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, fixed.data(), (int)fixed.size(), NULL, 0);
    UINT cp = n > 0 ? CP_UTF8 : CP_ACP;
    if (n <= 0) n = MultiByteToWideChar(CP_ACP, 0, fixed.data(), (int)fixed.size(), NULL, 0);
    std::wstring out(n > 0 ? n : 0, L'\0');
    if (n > 0) MultiByteToWideChar(cp, 0, fixed.data(), (int)fixed.size(), &out[0], n);
    return out;
}

DWORD WINAPI runThread(LPVOID param)
{
    RunJob* job = (RunJob*)param;
    SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
    HANDLE readEnd = NULL, writeEnd = NULL;
    DWORD code = (DWORD)-1;
    if (CreatePipe(&readEnd, &writeEnd, &sa, 0)) {
        SetHandleInformation(readEnd, HANDLE_FLAG_INHERIT, 0);
        STARTUPINFOW si;
        PROCESS_INFORMATION pi;
        memset(&si, 0, sizeof(si));
        memset(&pi, 0, sizeof(pi));
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = writeEnd;
        si.hStdError = writeEnd;
        si.hStdInput = INVALID_HANDLE_VALUE;
        std::vector<wchar_t> cl(job->commandLine.begin(), job->commandLine.end());
        cl.push_back(L'\0');
        if (CreateProcessW(NULL, &cl[0], NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, job->folder.c_str(), &si, &pi)) {
            CloseHandle(writeEnd);
            writeEnd = NULL;
            char buf[4096];
            DWORD got = 0;
            while (ReadFile(readEnd, buf, sizeof(buf), &got, NULL) && got > 0)
                PostMessageW(job->log, WM_LOG_APPEND, 0, (LPARAM) new std::wstring(logText(std::string(buf, got))));
            WaitForSingleObject(pi.hProcess, INFINITE);
            GetExitCodeProcess(pi.hProcess, &code);
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        } else {
            wchar_t msg[256];
            _snwprintf(msg, 255, L"cmd.exe could not be started: Windows error %lu\r\n", (unsigned long)GetLastError());
            msg[255] = L'\0';
            PostMessageW(job->log, WM_LOG_APPEND, 0, (LPARAM) new std::wstring(msg));
        }
    } else {
        PostMessageW(job->log, WM_LOG_APPEND, 0, (LPARAM) new std::wstring(L"The output pipe could not be created.\r\n"));
    }
    if (writeEnd) CloseHandle(writeEnd);
    if (readEnd) CloseHandle(readEnd);
    PostMessageW(job->log, WM_LOG_DONE, (WPARAM)code, 0);
    delete job;
    return 0;
}

void offerInjector(RunLog* rl)
{
    std::wstring text = L"The MP4 is complete:\n" + rl->output + L"\n\nOpen the Spatial Media Metadata Injector now? Tick \"spherical (360)\" and "
                        L"\"spatial audio (ambiX ACN/SN3D)\" there and inject into this file.";
    if (MessageBoxW(rl->window, text.c_str(), L"Deluge", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    if (!fileExists(rl->injector)) {
        MessageBoxW(rl->window, (L"The injector is not at\n" + rl->injector + L"\n\nSet its path in the Deluge window (Browse beside Spatial Media Metadata Injector.exe).").c_str(),
                    L"Deluge", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if ((INT_PTR)ShellExecuteW(rl->window, L"open", rl->injector.c_str(), NULL, rl->folder.c_str(), SW_SHOWNORMAL) <= 32)
        MessageBoxW(rl->window, (L"The injector could not be started:\n" + rl->injector).c_str(), L"Deluge", MB_OK | MB_ICONINFORMATION);
}

LRESULT CALLBACK logWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    RunLog* rl = (RunLog*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_SIZE:
        if (rl) { RECT rc; GetClientRect(hwnd, &rc); MoveWindow(rl->edit, 0, 0, rc.right, rc.bottom, TRUE); }
        return 0;
    case WM_LOG_APPEND: {
        std::wstring* s = (std::wstring*)lp;
        if (rl) logAppend(rl, *s);
        delete s;
        return 0;
    }
    case WM_LOG_DONE: {
        if (!rl) return 0;
        rl->running = false;
        wchar_t line[128];
        _snwprintf(line, 127, L"\r\n---- finished, exit code %ld%s\r\n", (long)(int)wp, wp == 0 ? L" (success)" : L"");
        line[127] = L'\0';
        logAppend(rl, line);
        SetWindowTextW(hwnd, wp == 0 ? L"Deluge run log: complete" : L"Deluge run log: failed");
        if (g_main) EnableWindow(GetDlgItem(g_main, IDC_BTN_RUN), TRUE);
        if (wp == 0) offerInjector(rl);
        return 0;
    }
    case WM_CLOSE:
        if (rl && rl->running && MessageBoxW(hwnd, L"ffmpeg is still running. Close the log anyway? The encode continues.", L"Deluge", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (rl) { DeleteObject(rl->font); delete rl; SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0); }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

HWND openRunLog(const std::wstring& command, const std::wstring& folder)
{
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = logWndProc;
        wc.hInstance = g_inst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.hIcon = LoadIconW(g_inst, MAKEINTRESOURCEW(IDI_DELUGE_APP));
        wc.lpszClassName = kLogClass;
        RegisterClassW(&wc);
        registered = true;
    }
    RunLog* rl = new RunLog;
    rl->running = true;
    rl->output = joinPath(folder, g_values[F_OUT]);
    rl->injector = g_values[F_INJECTOR];
    rl->folder = folder;
    rl->window = CreateWindowExW(WS_EX_APPWINDOW, kLogClass, L"Deluge run log: running", WS_OVERLAPPEDWINDOW,
                                 CW_USEDEFAULT, CW_USEDEFAULT, 900, 600, NULL, NULL, g_inst, NULL);
    rl->edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_READONLY,
                               0, 0, 0, 0, rl->window, NULL, g_inst, NULL);
    SendMessageW(rl->edit, EM_SETLIMITTEXT, 0, 0);
    rl->font = CreateFontW(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
    SendMessageW(rl->edit, WM_SETFONT, (WPARAM)rl->font, TRUE);
    SetWindowLongPtrW(rl->window, GWLP_USERDATA, (LONG_PTR)rl);
    RECT rc;
    GetClientRect(rl->window, &rc);
    MoveWindow(rl->edit, 0, 0, rc.right, rc.bottom, TRUE);
    ShowWindow(rl->window, SW_SHOWNORMAL);
    logAppend(rl, L"Folder: " + folder + L"\r\n" + command + L"\r\n\r\n");
    return rl->window;
}

// Run: the values are taken from the window, checked, saved, and the command
// executed through cmd.exe so that the shell's own messages (a missing
// ffmpeg, an unwritable folder) reach the log as well as ffmpeg's output.
void runEncode(HWND dlg)
{
    dialogToValues(dlg);
    std::wstring err = prefixError(g_values[F_PREFIX]);
    if (err.empty() && !dirExists(g_values[F_FOLDER])) err = L"The folder does not exist: " + g_values[F_FOLDER];
    if (err.empty() && !fileExists(g_values[F_FFMPEG])) err = L"ffmpeg.exe is not at: " + g_values[F_FFMPEG];
    if (err.empty() && !fileExists(joinPath(g_values[F_FOLDER], g_values[F_AUDIO]))) err = L"The audio file is not there: " + joinPath(g_values[F_FOLDER], g_values[F_AUDIO]);
    if (err.empty() && g_values[F_OUT].empty()) err = L"Enter the output MP4 name.";
    if (!err.empty()) { MessageBoxW(dlg, err.c_str(), L"Deluge", MB_OK | MB_ICONWARNING); return; }
    std::wstring first = g_values[F_FOLDER] + L"\\" + g_values[F_PREFIX] + L"_0000.bmp";
    std::wstring second = g_values[F_FOLDER] + L"\\" + g_values[F_PREFIX] + L"_0001.bmp";
    if (!fileExists(first) && !fileExists(second)
        && MessageBoxW(dlg, (L"No " + g_values[F_PREFIX] + L"_0000.bmp or _0001.bmp in " + g_values[F_FOLDER] + L".\n\nRun anyway?").c_str(),
                       L"Deluge", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    saveSettings();
    std::wstring command = assembleCommand();
    SetDlgItemTextW(dlg, IDC_PREVIEW, command.c_str());
    RunJob* job = new RunJob;
    job->folder = g_values[F_FOLDER];
    job->log = openRunLog(command, job->folder);
    wchar_t comspec[MAX_PATH];
    if (!GetEnvironmentVariableW(L"ComSpec", comspec, MAX_PATH)) wcscpy(comspec, L"cmd.exe");
    job->commandLine = quoted(comspec) + L" /c \"" + command + L"\"";   // cmd strips the outer pair when the line starts and ends with quotes
    EnableWindow(GetDlgItem(dlg, IDC_BTN_RUN), FALSE);
    HANDLE t = CreateThread(NULL, 0, runThread, job, 0, NULL);
    if (!t) {
        EnableWindow(GetDlgItem(dlg, IDC_BTN_RUN), TRUE);
        PostMessageW(job->log, WM_LOG_DONE, (WPARAM)-1, 0);
        delete job;
        return;
    }
    CloseHandle(t);
}

// ---------------------------------------------------------------- dialogs
INT_PTR CALLBACK aboutProc(HWND dlg, UINT msg, WPARAM wp, LPARAM)
{
    switch (msg) {
    case WM_INITDIALOG: {
        HICON icon = LoadIconW(g_inst, MAKEINTRESOURCEW(IDI_DELUGE_APP));
        SendMessageW(dlg, WM_SETICON, ICON_BIG, (LPARAM)icon);
        SendMessageW(dlg, WM_SETICON, ICON_SMALL, (LPARAM)icon);
        SetDlgItemTextW(dlg, IDC_DELUGE_TEXT,
                        L"Deluge " TLR_VERSION_WSTRING L"\n"
                        L"Assembles a rendered frame sequence and an audio file into an MP4 with ffmpeg, "
                        L"as the farm's deluge batch file did, with every parameter editable.\n\n"
                        L"Part of Thunderhead / Lightning Rod " TLR_VERSION_WSTRING L".");
        return TRUE;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL) { EndDialog(dlg, LOWORD(wp)); return TRUE; }
        break;
    case WM_CLOSE: EndDialog(dlg, IDCANCEL); return TRUE;
    }
    return FALSE;
}

INT_PTR CALLBACK mainProc(HWND dlg, UINT msg, WPARAM wp, LPARAM)
{
    switch (msg) {
    case WM_INITDIALOG: {
        g_main = dlg;
        HICON icon = LoadIconW(g_inst, MAKEINTRESOURCEW(IDI_DELUGE_APP));
        SendMessageW(dlg, WM_SETICON, ICON_BIG, (LPARAM)icon);
        SendMessageW(dlg, WM_SETICON, ICON_SMALL, (LPARAM)icon);
        SetWindowTextW(dlg, L"Deluge " TLR_VERSION_WSTRING L": frames to MP4");
        loadSettings();
        valuesToDialog(dlg);
        SetDlgItemTextW(dlg, IDC_PREVIEW, assembleCommand().c_str());
        return TRUE;
    }
    case WM_COMMAND: {
        int id = LOWORD(wp);
        for (int i = 0; i < F_COUNT; ++i) {
            if (kFields[i].browseId != id) continue;
            if (kFields[i].kind == KindFolder) browseFolder(dlg); else browseFile(dlg, i);
            return TRUE;
        }
        switch (id) {
        case IDC_BTN_PREVIEW:
            dialogToValues(dlg);
            SetDlgItemTextW(dlg, IDC_PREVIEW, assembleCommand().c_str());
            return TRUE;
        case IDC_BTN_RUN: runEncode(dlg); return TRUE;
        case IDC_BTN_DEFAULTS:
            if (MessageBoxW(dlg, L"Restore every value to the batch file's defaults?", L"Deluge", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                for (int i = 0; i < F_COUNT; ++i) g_values[i] = defaultValue(i);
                valuesToDialog(dlg);
                SetDlgItemTextW(dlg, IDC_PREVIEW, assembleCommand().c_str());
            }
            return TRUE;
        case IDC_BTN_SAVE: {
            dialogToValues(dlg);
            std::wstring file = exeDirectory() + L"\\" + kSettingsName;
            MessageBoxW(dlg, (saveSettings() ? L"Saved to " + file : L"Could not write " + file).c_str(), L"Deluge", MB_OK | MB_ICONINFORMATION);
            return TRUE;
        }
        case IDC_BTN_ABOUT: DialogBoxW(g_inst, MAKEINTRESOURCEW(IDD_DELUGE_ABOUT), dlg, aboutProc); return TRUE;
        case IDCANCEL: DestroyWindow(dlg); return TRUE;
        }
        return FALSE;
    }
    case WM_CLOSE: DestroyWindow(dlg); return TRUE;
    case WM_DESTROY: g_main = NULL; PostQuitMessage(0); return TRUE;
    }
    return FALSE;
}

} // namespace

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int)
{
    g_inst = inst;
    CoInitialize(NULL);
    HWND dlg = CreateDialogW(inst, MAKEINTRESOURCEW(IDD_DELUGE_MAIN), NULL, mainProc);
    if (!dlg) return 1;
    ShowWindow(dlg, SW_SHOWNORMAL);
    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        if (g_main && IsDialogMessageW(g_main, &m)) continue;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    CoUninitialize();
    return 0;
}
