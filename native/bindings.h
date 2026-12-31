#pragma once
#include <windows.h>
#include <cwchar>

struct Binding {
    unsigned key;
    unsigned mods;
    bool hold;
    unsigned prefix[4]{};
};
constexpr unsigned ctrl = 1, shift = 2, alt = 4, win = 8;
struct Profile {
    unsigned doubleMs=300, holdMs=550;
    bool validTiming() const {
        return doubleMs>=100 && doubleMs<=1000 && holdMs>=250 && holdMs<=3000;
    }
    Binding rows[6] = {
        {'C',ctrl,false}, {'V',alt,false}, {VK_BACK,0,false},
        {'V',ctrl,false}, {VK_RETURN,0,false}, {VK_RMENU,0,true}
    };
};
constexpr unsigned wheelUp = 256, wheelDown = 257;
struct Choice { unsigned key; const wchar_t* name; };
constexpr Choice named[] = {
    {0,L"禁用"},{VK_RMENU,L"右 Alt · 语音"},{VK_RETURN,L"Enter · 回车"},
    {VK_BACK,L"Backspace · 退格"},{VK_DELETE,L"Delete · 删除"},{VK_ESCAPE,L"Esc"},
    {VK_TAB,L"Tab"},{VK_SPACE,L"空格"},{VK_INSERT,L"Insert"},
    {VK_HOME,L"Home"},{VK_END,L"End"},{VK_PRIOR,L"Page Up"},{VK_NEXT,L"Page Down"},
    {VK_LEFT,L"←"},{VK_RIGHT,L"→"},{VK_UP,L"↑"},{VK_DOWN,L"↓"},
    {VK_LBUTTON,L"鼠标左键"},{VK_RBUTTON,L"鼠标右键"},{VK_MBUTTON,L"鼠标中键"},
    {VK_XBUTTON1,L"侧键 1 · 后退"},{VK_XBUTTON2,L"侧键 2 · 前进"},
    {wheelUp,L"滚轮向上"},{wheelDown,L"滚轮向下"},
    {VK_LMENU,L"左 Alt"},{VK_LCONTROL,L"左 Ctrl"},{VK_RCONTROL,L"右 Ctrl"},
    {VK_LSHIFT,L"左 Shift"},{VK_RSHIFT,L"右 Shift"},{VK_LWIN,L"左 Win"},{VK_RWIN,L"右 Win"},
    {VK_SNAPSHOT,L"Print Screen"},{VK_CAPITAL,L"Caps Lock"},{VK_SCROLL,L"Scroll Lock"},
    {VK_PAUSE,L"Pause"},{VK_NUMLOCK,L"Num Lock"},
    {VK_VOLUME_MUTE,L"静音"},{VK_VOLUME_UP,L"音量 +"},{VK_VOLUME_DOWN,L"音量 −"},
    {VK_MEDIA_PLAY_PAUSE,L"播放 / 暂停"},{VK_MEDIA_NEXT_TRACK,L"下一首"},
    {VK_MEDIA_PREV_TRACK,L"上一首"},{VK_MEDIA_STOP,L"停止播放"},
    {VK_BROWSER_BACK,L"浏览器后退"},{VK_BROWSER_FORWARD,L"浏览器前进"},
    {VK_BROWSER_REFRESH,L"刷新"},{VK_BROWSER_HOME,L"浏览器主页"},
    {VK_OEM_1,L";"},{VK_OEM_PLUS,L"="},{VK_OEM_COMMA,L","},{VK_OEM_MINUS,L"-"},
    {VK_OEM_PERIOD,L"."},{VK_OEM_2,L"/"},{VK_OEM_3,L"\x60"},{VK_OEM_4,L"["},
    {VK_OEM_5,L"\\"},{VK_OEM_6,L"]"},{VK_OEM_7,L"'"},
    {VK_ADD,L"小键盘 +"},{VK_SUBTRACT,L"小键盘 −"},{VK_MULTIPLY,L"小键盘 ×"},
    {VK_DIVIDE,L"小键盘 ÷"},{VK_DECIMAL,L"小键盘 ."}
};

inline bool allowed(unsigned k) {
    if ((k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9') ||
        (k >= VK_F1 && k <= VK_F24) || (k >= VK_NUMPAD0 && k <= VK_NUMPAD9)) return true;
    for (auto item : named) if (item.key == k) return true;
    return false;
}

inline unsigned modifier(unsigned k) {
    switch(k) {
        case VK_LCONTROL: case VK_RCONTROL: return ctrl;
        case VK_LSHIFT: case VK_RSHIFT: return shift;
        case VK_LMENU: case VK_RMENU: return alt;
        case VK_LWIN: case VK_RWIN: return win;
    }
    return 0;
}
// Explicit chords store the first 0..4 keys before the final key. Version 1
// kept left-hand modifiers as a bit mask, expanded in the original order.
struct KeyChord {
    unsigned keys[5]{}, n{};
    bool has(unsigned k) const {
        for (unsigned i=0;i<n;++i) if (keys[i]==k) return true;
        return false;
    }
    bool add(unsigned k) {
        if (!k || !allowed(k) || n>=5 || has(k)) return false;
        if (n && keys[n-1]>=wheelUp) {
            if (k>=wheelUp) return false;
            keys[n]=keys[n-1];
            keys[n-1]=k;
        } else keys[n]=k;
        ++n;
        return true;
    }
    void remove(unsigned k) {
        for (unsigned i=0;i<n;++i) if (keys[i]==k) {
            while (i+1<n) { keys[i]=keys[i+1]; ++i; }
            keys[--n]=0;
            return;
        }
    }
    bool load(Binding b) {
        *this={};
        if (b.mods>15 || (b.mods & modifier(b.key))) return false;
        if (b.mods & ctrl) add(VK_LCONTROL);
        if (b.mods & shift) add(VK_LSHIFT);
        if (b.mods & alt) add(VK_LMENU);
        if (b.mods & win) add(VK_LWIN);
        bool gap=false;
        for (auto k:b.prefix) {
            if (!k) gap=true;
            else if (gap || b.mods || k>=wheelUp || !add(k)) return false;
        }
        return b.key ? add(b.key) : n==0;
    }
    Binding binding(bool hold) const {
        Binding b{};
        if (n) {
            b.key=keys[n-1];
            b.hold=hold && b.key<wheelUp;
            for (unsigned i=0;i+1<n;++i) b.prefix[i]=keys[i];
        }
        return b;
    }
};
inline bool valid(int row, Binding b) {
    KeyChord c;
    return c.load(b) && (!b.hold || (row%3==2 && b.key && b.key<wheelUp));
}

inline wchar_t configPath[MAX_PATH]{};
inline bool initPath(const wchar_t* file) {
    DWORD n = GetModuleFileNameW(nullptr, configPath, MAX_PATH);
    if (!n || n >= MAX_PATH) return false;
    auto slash = wcsrchr(configPath, L'\\');
    if (!slash || slash-configPath + 1 + wcslen(file) >= MAX_PATH-5) return false;
    slash[1] = 0;
    return wcscat_s(configPath, file) == 0;
}

// Fixed-size, versioned file. Never load a partial or unsupported profile.
struct DiskProfile {
    DWORD version = 0x314b534d;
    DWORD rows[6]{};
};
struct DiskChords {
    DWORD version = 0x324b534d;
    WORD keys[6][5]{};
    BYTE holds[6]{};
    WORD reserved{};
};
struct DiskSettings {
    DiskChords bindings{};
    WORD doubleMs{}, holdMs{};
    DiskSettings() { bindings.version=0x334b534d; }
};
inline bool loadProfile(Profile& profile) {
    HANDLE f = CreateFileW(configPath, GENERIC_READ, FILE_SHARE_READ|FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        if (GetLastError() != ERROR_FILE_NOT_FOUND) return false;
        profile = Profile{};
        return true;
    }
    DiskProfile old;
    DiskSettings settings;
    auto& d=settings.bindings;
    DWORD size=GetFileSize(f,nullptr), read=0;
    bool legacy=size==sizeof(old);
    void* data=legacy ? static_cast<void*>(&old) : static_cast<void*>(&settings);
    bool ok=(legacy || size==sizeof(d) || size==sizeof(settings)) && ReadFile(f,data,size,&read,nullptr) && read==size;
    CloseHandle(f);
    if (!ok || (legacy && old.version!=DiskProfile{}.version) || d.reserved) return false;
    Profile candidate;
    if (size==sizeof(settings)) {
        if (d.version!=DiskSettings{}.bindings.version) return false;
        candidate.doubleMs=settings.doubleMs;
        candidate.holdMs=settings.holdMs;
        if (!candidate.validTiming()) return false;
    } else if (!legacy && d.version!=DiskChords{}.version) return false;
    for (int i=0; i<6; ++i) {
        if (legacy) {
            auto bits=old.rows[i];
            if (bits>=16384) return false;
            candidate.rows[i]={bits & 511u,(bits>>9)&15u,(bits&8192u)!=0};
        } else {
            KeyChord c;
            bool gap=false;
            for (auto k:d.keys[i]) {
                if (!k) gap=true;
                else if (gap || (c.n && c.keys[c.n-1]>=wheelUp) || !c.add(k)) return false;
            }
            candidate.rows[i]=c.binding(d.holds[i]!=0);
            if (d.holds[i]!=static_cast<BYTE>(candidate.rows[i].hold)) return false;
        }
        if (!valid(i,candidate.rows[i])) return false;
    }
    profile = candidate;
    return true;
}
inline bool saveProfile(const Profile& p) {
    if (!p.validTiming()) return false;
    DiskSettings settings;
    settings.doubleMs=static_cast<WORD>(p.doubleMs);
    settings.holdMs=static_cast<WORD>(p.holdMs);
    auto& d=settings.bindings;
    for (int i=0; i<6; ++i) {
        auto b=p.rows[i];
        KeyChord c;
        if (!valid(i,b) || !c.load(b)) return false;
        for (unsigned j=0;j<c.n;++j) d.keys[i][j]=static_cast<WORD>(c.keys[j]);
        d.holds[i]=b.hold;
    }
    wchar_t tmp[MAX_PATH];
    wcscpy_s(tmp,configPath);
    wcscat_s(tmp,L".tmp");
    HANDLE f = CreateFileW(tmp,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD n = 0;
    bool ok = WriteFile(f,&settings,sizeof(settings),&n,nullptr) && n == sizeof(settings) && FlushFileBuffers(f);
    CloseHandle(f);
    return ok && MoveFileExW(tmp,configPath,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}

constexpr UINT reloadProfile = WM_APP + 3;
constexpr wchar_t className[] = L"MouseSidekickNative";
int panel(HINSTANCE instance, bool test);
void openPanel();

// Explicit dimensions select the artwork for the actual taskbar scale.
inline HICON appIcon(int metric) {
    auto old=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);
    int size=GetSystemMetricsForDpi(metric,GetDpiForSystem());
    if (old) SetThreadDpiAwarenessContext(old);
    return static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1),
        IMAGE_ICON,size,size,LR_DEFAULTCOLOR));
}
inline void setWindowIcons(HWND h) {
    static HICON large=appIcon(SM_CXICON);
    static HICON smallIcon=appIcon(SM_CXSMICON);
    SendMessageW(h,WM_SETICON,ICON_BIG,reinterpret_cast<LPARAM>(large));
    SendMessageW(h,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(smallIcon));
}
