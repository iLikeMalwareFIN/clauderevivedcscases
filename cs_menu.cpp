// HOME menu for CS:GO Legacy + csgo_gc (GT-610 fork). Offline use only.
// Build as x86: see build.bat
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <winsock2.h>
#include <windows.h>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include "kv.h"

namespace {

enum { ID_CASES = 100, ID_COUNT, ID_GIVE, ID_ODDS, ID_VALUE, ID_SET, ID_SAVE };

struct Case { std::string name, def, key; };

HMODULE g_self;
HWND g_wnd, g_game, g_cases, g_count, g_odds, g_value, g_status;
std::vector<Case> g_list;
std::vector<std::string> g_names, g_values; // rarity weights

std::string DirOf(HMODULE m) {
    char p[MAX_PATH]{};
    GetModuleFileNameA(m, p, MAX_PATH);
    std::string s = p;
    return s.substr(0, s.find_last_of("\\/") + 1);
}
std::string IniPath()   { return DirOf(g_self) + "cs_menu.ini"; }
std::string GcConfig()  { return DirOf(nullptr) + "csgo_gc\\config.txt"; }
std::string ItemsGame() { return DirOf(nullptr) + "csgo\\scripts\\items\\items_game.txt"; }

std::string Slurp(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::string Ini(const char* key, const char* def) {
    char buf[512];
    GetPrivateProfileStringA("rcon", key, def, buf, sizeof buf, IniPath().c_str());
    return buf;
}

void Status(const std::string& s) { SetWindowTextA(g_status, s.c_str()); }

// ---- Source RCON client (localhost only) ----
bool SendPacket(SOCKET s, int id, int type, const std::string& body) {
    int size = (int)body.size() + 10;
    std::string p;
    p.append((const char*)&size, 4);
    p.append((const char*)&id, 4);
    p.append((const char*)&type, 4);
    p += body;
    p.append(2, '\0');
    return send(s, p.data(), (int)p.size(), 0) == (int)p.size();
}

bool RecvAll(SOCKET s, char* d, int n) {
    while (n > 0) {
        int r = recv(s, d, n, 0);
        if (r <= 0) return false;
        d += r;
        n -= r;
    }
    return true;
}

bool RecvPacket(SOCKET s, int& id, int& type, std::string& body) {
    int size = 0;
    if (!RecvAll(s, (char*)&size, 4) || size < 10 || size > 65536) return false;
    std::vector<char> buf(size);
    if (!RecvAll(s, buf.data(), size)) return false;
    memcpy(&id, &buf[0], 4);
    memcpy(&type, &buf[4], 4);
    body.assign(buf.data() + 8, size - 10);
    return true;
}

std::string Rcon(const std::string& cmd) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return "ERR socket";
    DWORD timeout = 3000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof timeout);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons((u_short)atoi(Ini("port", "27015").c_str()));

    std::string out = "ERR cannot connect - is RCON enabled in csgo_gc\\config.txt?";
    if (connect(s, (sockaddr*)&a, sizeof a) == 0 && SendPacket(s, 1, 3, Ini("password", ""))) {
        int id = 0, type = -1;
        std::string body;
        while (RecvPacket(s, id, type, body) && type != 2) {}
        if (type != 2 || id == -1) out = "ERR RCON login failed";
        else if (SendPacket(s, 2, 2, cmd) && RecvPacket(s, id, type, body))
            out = body.empty() ? "OK" : body;
        else out = "ERR no reply";
    }
    closesocket(s);
    return out;
}

std::string GiveItem(const std::string& def) {
    std::string cmd = Ini("give_command", "give_item {def}");
    size_t p = cmd.find("{def}");
    if (p == std::string::npos) return "ERR give_command needs {def}";
    cmd.replace(p, 5, def);
    return Rcon(cmd);
}

void GiveSelected() {
    int i = (int)SendMessageA(g_cases, LB_GETCURSEL, 0, 0);
    if (i < 0 || i >= (int)g_list.size()) return Status("Pick a case first.");
    const Case& c = g_list[i];
    if (c.key.empty()) return Status("No key found. Use Name=case,key in cs_menu.ini");
    int n = (int)GetDlgItemInt(g_wnd, ID_COUNT, nullptr, FALSE);
    n = n < 1 ? 1 : (n > 20 ? 20 : n);
    std::string reply;
    int done = 0;
    for (; done < n; ++done) {
        reply = GiveItem(c.def);
        if (reply.rfind("ERR", 0) == 0) break;
        reply = GiveItem(c.key);
        if (reply.rfind("ERR", 0) == 0) break;
    }
    Status(std::to_string(done) + " x " + c.name + " + key.  " + reply);
}

// ---- data ----
void LoadCases() {
    const auto keys = kv::CaseKeys(Slurp(ItemsGame()));
    char buf[8192]{};
    GetPrivateProfileSectionA("cases", buf, sizeof buf, IniPath().c_str());
    for (const char* p = buf; *p; p += strlen(p) + 1) {
        std::string line = p;
        size_t eq = line.find('=');
        if (line[0] == ';' || eq == std::string::npos) continue;
        Case c{line.substr(0, eq), line.substr(eq + 1), ""};
        size_t comma = c.def.find(',');
        if (comma != std::string::npos) {
            c.key = c.def.substr(comma + 1);
            c.def.resize(comma);
        } else {
            auto it = keys.find(c.def);
            if (it != keys.end()) c.key = it->second;
        }
        g_list.push_back(c);
        SendMessageA(g_cases, LB_ADDSTRING, 0, (LPARAM)c.name.c_str());
    }
}

void ShowOdds() {
    SendMessageA(g_odds, LB_RESETCONTENT, 0, 0);
    for (size_t i = 0; i < g_names.size(); ++i) {
        std::string row = g_names[i] + "  =  " + g_values[i];
        SendMessageA(g_odds, LB_ADDSTRING, 0, (LPARAM)row.c_str());
    }
}

void LoadOdds() {
    for (const auto& w : kv::Weights(Slurp(GcConfig()))) {
        g_names.push_back(w.first.s);
        g_values.push_back(w.second.s);
    }
    ShowOdds();
    if (g_names.empty()) Status("No rarity_weights block found in csgo_gc\\config.txt");
}

void SetOdd() {
    int i = (int)SendMessageA(g_odds, LB_GETCURSEL, 0, 0);
    char buf[32]{};
    GetWindowTextA(g_value, buf, sizeof buf);
    char* end = nullptr;
    double v = strtod(buf, &end);
    if (i < 0 || end == buf || *end || !(v >= 0)) return Status("Pick a row and type a number (0 or more).");
    g_values[i] = buf;
    ShowOdds();
    SendMessageA(g_odds, LB_SETCURSEL, i, 0);
    Status("Changed. Press Save to write it.");
}

void SaveOdds() {
    const std::string path = GcConfig();
    std::string text = Slurp(path);
    if (!kv::SetWeights(text, g_values)) return Status("Save failed: config.txt changed or has no weights.");
    CopyFileA(path.c_str(), (path + ".bak").c_str(), TRUE); // keeps the first backup
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    f << text;
    Status(f.good() ? "Saved. Restart the game to apply." : "Could not write config.txt");
}

// ---- window ----
HWND Make(const char* cls, const char* text, DWORD style, int x, int y, int w, int h, int id) {
    HWND c = CreateWindowExA(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                             g_wnd, (HMENU)(INT_PTR)id, g_self, nullptr);
    SendMessageA(c, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return c;
}

void BuildUi() {
    const DWORD list = WS_BORDER | WS_VSCROLL | WS_TABSTOP | LBS_NOTIFY;
    Make("STATIC", "Cases", 0, 10, 8, 250, 18, 0);
    g_cases = Make("LISTBOX", "", list, 10, 30, 250, 260, ID_CASES);
    Make("STATIC", "Amount", 0, 10, 298, 50, 18, 0);
    g_count = Make("EDIT", "1", WS_BORDER | ES_NUMBER, 65, 295, 40, 22, ID_COUNT);
    Make("BUTTON", "Give case + key", WS_TABSTOP, 115, 293, 145, 26, ID_GIVE);
    Make("STATIC", "Odds (relative rarity weights)", 0, 275, 8, 240, 18, 0);
    g_odds = Make("LISTBOX", "", list, 275, 30, 240, 190, ID_ODDS);
    g_value = Make("EDIT", "", WS_BORDER, 275, 230, 160, 22, ID_VALUE);
    Make("BUTTON", "Set", WS_TABSTOP, 445, 228, 70, 26, ID_SET);
    Make("BUTTON", "Save odds", WS_TABSTOP, 275, 262, 240, 26, ID_SAVE);
    g_status = Make("STATIC", "HOME hides this menu.", 0, 10, 332, 505, 70, 0);
}

void Toggle() {
    if (IsWindowVisible(g_wnd)) {
        ShowWindow(g_wnd, SW_HIDE);
        if (g_game) SetForegroundWindow(g_game);
    } else {
        g_game = GetForegroundWindow();
        ShowWindow(g_wnd, SW_SHOW);
        SetForegroundWindow(g_wnd);
        ClipCursor(nullptr);
    }
}

LRESULT CALLBACK Proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_TIMER: {
        static bool was = false;
        bool down = (GetAsyncKeyState(VK_HOME) & 0x8000) != 0;
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        if (down && !was && pid == GetCurrentProcessId()) Toggle();
        was = down;
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == ID_GIVE) GiveSelected();
        else if (LOWORD(wp) == ID_SET) SetOdd();
        else if (LOWORD(wp) == ID_SAVE) SaveOdds();
        else if (LOWORD(wp) == ID_ODDS && HIWORD(wp) == LBN_SELCHANGE) {
            int i = (int)SendMessageA(g_odds, LB_GETCURSEL, 0, 0);
            if (i >= 0 && i < (int)g_values.size()) SetWindowTextA(g_value, g_values[i].c_str());
        }
        return 0;
    case WM_CLOSE:
        Toggle();
        return 0;
    }
    return DefWindowProcA(h, msg, wp, lp);
}

DWORD WINAPI Run(LPVOID) {
    // Hard requirement: -insecure means VAC is off and VAC servers are unreachable
    if (!strstr(GetCommandLineA(), "-insecure")) {
        MessageBoxA(nullptr, "Add -insecure to the launch options. Menu not loaded.",
                    "cs_menu", MB_ICONWARNING);
        FreeLibraryAndExitThread(g_self, 0);
    }
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    WNDCLASSA wc{};
    wc.lpfnWndProc = Proc;
    wc.hInstance = g_self;
    wc.lpszClassName = "cs_menu";
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassA(&wc);
    g_wnd = CreateWindowExA(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "cs_menu", "Local inventory",
                            WS_CAPTION | WS_SYSMENU, 120, 120, 542, 450, nullptr, nullptr, g_self, nullptr);
    BuildUi();
    LoadCases();
    LoadOdds();
    SetTimer(g_wnd, 1, 30, nullptr);

    MSG m;
    while (GetMessageA(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageA(&m);
    }
    return 0;
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = inst;
        DisableThreadLibraryCalls(inst);
        if (HANDLE t = CreateThread(nullptr, 0, Run, nullptr, 0, nullptr)) CloseHandle(t);
    }
    return TRUE;
}
