#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <imm.h>
#include "gestures.h"
#include "output.h"

namespace {
constexpr UINT tray = WM_APP + 1, edge = WM_APP + 2;
constexpr UINT_PTR timer = 1, stopProbe = 2;
HWND window;
HHOOK mouse, keyboard;
Engine engine;
bool live, paused;
// Track physical edges independently of Windows state for swallowed X buttons.
bool physical[2]{};
Profile profile;
unsigned active[5]{}, count;
Action owner = Action::none;
Tick started;
NOTIFYICONDATAW icon{};
UINT taskbar;
constexpr UINT readyQuery=WM_APP+4, iconReady=WM_APP+5;
constexpr UINT readPause=WM_APP+6, changePause=WM_APP+7;
constexpr UINT_PTR startDeadline=3;
bool registered=false;
constexpr wchar_t windowTitle[]=L"MouseSidekick Native";
constexpr wchar_t probeClass[]=L"MouseSidekickMemoryProbe";
constexpr wchar_t tooltip[]=L"MouseSidekick · 单击设置，右键暂停或退出";

void prepareIcon(HWND target,bool remap,bool load=true) {
    icon.cbSize=sizeof(icon);
    icon.hWnd=target;
    icon.uID=1;
    icon.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;
    icon.uCallbackMessage=tray;
    if (load) icon.hIcon=appIcon(SM_CXSMICON);
    wcscpy_s(icon.szTip,remap ? tooltip : L"MouseSidekick 测量 · 不改键");
}

// The worker only starts this same executable by absolute path. Keep Windows
// profile and locale paths, without inheriting the launching shell's toolchain.
bool workerEnvironment(wchar_t* block,DWORD capacity) {
    constexpr const wchar_t* names[]={
        L"ALLUSERSPROFILE",L"APPDATA",L"CommonProgramFiles",L"CommonProgramFiles(x86)",
        L"CommonProgramW6432",L"COMPUTERNAME",L"ComSpec",L"HOMEDRIVE",L"HOMEPATH",
        L"LOCALAPPDATA",L"NUMBER_OF_PROCESSORS",L"OS",L"PROCESSOR_ARCHITECTURE",
        L"ProgramData",L"ProgramFiles",L"ProgramFiles(x86)",L"ProgramW6432",L"PUBLIC",
        L"SESSIONNAME",L"SystemDrive",L"SystemRoot",L"TEMP",L"TMP",L"USERDOMAIN",
        L"USERNAME",L"USERPROFILE",L"windir"
    };
    DWORD pos=0;
    bool systemRoot=false;
    for (auto name:names) {
        DWORD n=static_cast<DWORD>(wcslen(name));
        if (pos+n+3>=capacity) return false;
        DWORD left=capacity-pos-n-2;
        DWORD len=GetEnvironmentVariableW(name,block+pos+n+1,left);
        if (!len) continue;
        if (len>=left) return false;
        if (!lstrcmpiW(name,L"SystemRoot")) systemRoot=true;
        memcpy(block+pos,name,n*sizeof(wchar_t));
        block[pos+n]=L'=';
        pos+=n+len+2;
    }
    block[pos]=0;
    return systemRoot;
}

// The one-shot launcher owns the shell calls. Explorer routes notifications to
// the worker's HWND. Register only after the worker confirms its hook is ready.
int launch(bool remap) {
    wchar_t path[MAX_PATH]{}, line[MAX_PATH+32]{};
    DWORD len=GetModuleFileNameW(nullptr,path,MAX_PATH);
    if (!len || len>=MAX_PATH) return 10;
    swprintf_s(line,L"\"%s\" %s",path,remap ? L"--worker" : L"--probe-worker");
    STARTUPINFOW startup{sizeof(STARTUPINFOW)};
    PROCESS_INFORMATION worker{};
    wchar_t env[4096]{};
    bool compact=workerEnvironment(env,4096);
    if (!CreateProcessW(path,line,nullptr,nullptr,FALSE,CREATE_UNICODE_ENVIRONMENT,
                        compact ? env : nullptr,nullptr,&startup,&worker)) return 11;
    CloseHandle(worker.hThread);
    int result=12;
    Tick until=GetTickCount64()+6000;
    while (GetTickCount64()<until) {
        if (WaitForSingleObject(worker.hProcess,25)==WAIT_OBJECT_0) {
            DWORD exitCode=0;
            GetExitCodeProcess(worker.hProcess,&exitCode);
            result=static_cast<int>(exitCode);
            break;
        }
        HWND target=FindWindowW(remap ? className : probeClass,windowTitle);
        DWORD pid=0;
        if (!target || !GetWindowThreadProcessId(target,&pid) || pid!=worker.dwProcessId) continue;
        DWORD_PTR ready=0;
        if (!SendMessageTimeoutW(target,readyQuery,0,0,SMTO_ABORTIFHUNG,300,&ready) || !ready) continue;
        prepareIcon(target,remap);
        if (icon.hIcon && Shell_NotifyIconW(NIM_ADD,&icon) && PostMessageW(target,iconReady,0,0)) {
            result=0;
        } else {
            PostMessageW(target,WM_CLOSE,0,0);
            result=7;
        }
        break;
    }
    CloseHandle(worker.hProcess);
    return result;
}


// Menu rendering and shell bookkeeping stay in short-lived processes. The
// worker keeps pumping messages while the menu is displayed.
bool startMenuProcess(bool restore) {
    wchar_t path[MAX_PATH]{}, line[MAX_PATH+32]{};
    DWORD len=GetModuleFileNameW(nullptr,path,MAX_PATH);
    if (!len || len>=MAX_PATH) return false;
    swprintf_s(line,L"\"%s\" %s",path,restore ? L"--restore-tray" : L"--menu");
    STARTUPINFOW startup{sizeof(STARTUPINFOW)};
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(path,line,nullptr,nullptr,FALSE,0,nullptr,nullptr,&startup,&process)) return false;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

int menuProcess(bool restore) {
    HWND target=FindWindowW(className,windowTitle);
    if (!target) return 1;
    DWORD_PTR status=0;
    if (!SendMessageTimeoutW(target,readPause,0,0,SMTO_ABORTIFHUNG,1500,&status) || !status) return 2;
    bool wasPaused=status==2;
    if (!restore) {
        HANDLE menuGuard=CreateMutexW(nullptr,FALSE,L"Local\\MouseSidekickMenuV1");
        if (!menuGuard || GetLastError()==ERROR_ALREADY_EXISTS) return 0;
        HWND menuOwner=CreateWindowW(L"Static",L"MouseSidekick Menu",WS_POPUP,
                                  0,0,0,0,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        HMENU menu=CreatePopupMenu();
        if (!menu || !menuOwner) return 3;
        AppendMenuW(menu,MF_STRING,3,L"侧键设置");
        AppendMenuW(menu,MF_STRING,1,wasPaused ? L"恢复改键" : L"暂停改键");
        AppendMenuW(menu,MF_STRING,2,L"退出");
        POINT pt{};
        GetCursorPos(&pt);
        SetForegroundWindow(menuOwner);
        int command=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,menuOwner,nullptr);
        DestroyMenu(menu);
        DestroyWindow(menuOwner);
        CloseHandle(menuGuard);
        if (target!=FindWindowW(className,windowTitle)) return 0;
        if (command==3) openPanel();
        if (command==2) PostMessageW(target,WM_CLOSE,0,0);
        if (command!=1) return 0;
        if (!SendMessageTimeoutW(target,changePause,!wasPaused,0,SMTO_ABORTIFHUNG,1500,&status)) return 4;
        wasPaused=status==2;
    }
    prepareIcon(target,true);
    if (wasPaused) wcscpy_s(icon.szTip,L"MouseSidekick · 已暂停");
    if (!restore) icon.uFlags=NIF_TIP;
    if (Shell_NotifyIconW(restore ? NIM_ADD : NIM_MODIFY,&icon)) return 0;
    // Explorer can take a moment to recreate its notification area.
    if (restore) {
        for (int i=0;i<4 && FindWindowW(className,windowTitle)==target;++i) {
            Sleep(300);
            if (Shell_NotifyIconW(NIM_ADD,&icon) || Shell_NotifyIconW(NIM_MODIFY,&icon)) return 0;
        }
        if (FindWindowW(className,windowTitle)==target) PostMessageW(target,WM_CLOSE,0,0);
    }
    return 5;
}

bool pressed(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

// A physical press during a hold transfers ownership back to the user.
void relinquish(unsigned vk) {
    for (unsigned i=0;i<count;++i) if (active[i]==vk) active[i]=0;
}
LRESULT CALLBACK observe(int code, WPARAM w, LPARAM l) {
    if (code == HC_ACTION) {
        const auto& ev = *reinterpret_cast<KBDLLHOOKSTRUCT*>(l);
        if (!(ev.flags & LLKHF_INJECTED)) relinquish(ev.vkCode);
    }
    return CallNextHookEx(nullptr, code, w, l);
}

void release() {
    owner = Action::none;
    while (count) {
        if (active[count-1]) {
            INPUT up = input(active[count-1],true);
            if (!SendInput(1,&up,sizeof(INPUT))) return;
        }
        --count;
    }
    if (keyboard) {
        UnhookWindowsHookEx(keyboard);
        keyboard = nullptr;
    }
}
void reset() {
    engine = {};
    release();
    if (!count && window) KillTimer(window,timer);
}

void emit(Action action, Context target) {
    if (!live) return;
    if (action == Action::none) return;
    if (action == Action::frontUp || action == Action::rearUp) {
        if (owner == action) release();
        return;
    }
    if (paused || count || !target || target != reinterpret_cast<Context>(GetForegroundWindow())) return;
    Binding b = profile.rows[static_cast<unsigned>(action)];
    if (!b.key || pressed(VK_CONTROL) || pressed(VK_MENU) || pressed(VK_SHIFT) ||
        pressed(VK_LWIN) || pressed(VK_RWIN)) return;
    Sequence seq(b);
    if (!seq.total) return;
    for (unsigned i=0;i<seq.downs;++i) {
        unsigned k=seq.keys[i];
        if (k<wheelUp && k!=VK_XBUTTON1 && k!=VK_XBUTTON2 && pressed(static_cast<int>(k))) return;
    }
    if (b.hold) {
        if (!physical[action==Action::rearHold ? 0 : 1]) return;
        keyboard = SetWindowsHookExW(WH_KEYBOARD_LL, observe, GetModuleHandleW(nullptr), 0);
        if (!keyboard) return;
    }
    started = GetTickCount64();
    unsigned sent = SendInput(seq.total,seq.events,sizeof(INPUT));
    count = seq.outstanding(sent);
    for (unsigned i=0;i<count;++i) active[i] = seq.keys[i];
    if (sent != seq.total || !b.hold) release();
    else owner = action==Action::frontHold ? Action::frontUp : Action::rearUp;
}

LRESULT CALLBACK onMouse(int code, WPARAM w, LPARAM l) {
    if (code == HC_ACTION && count && (w==WM_LBUTTONDOWN || w==WM_RBUTTONDOWN || w==WM_MBUTTONDOWN)) {
        if (!(reinterpret_cast<MSLLHOOKSTRUCT*>(l)->flags & LLMHF_INJECTED))
            relinquish(w==WM_LBUTTONDOWN ? VK_LBUTTON : w==WM_RBUTTONDOWN ? VK_RBUTTON : VK_MBUTTON);
    }
    if (code == HC_ACTION && registered && live && !paused && (w == WM_XBUTTONDOWN || w == WM_XBUTTONUP)) {
        const auto& ev = *reinterpret_cast<MSLLHOOKSTRUCT*>(l);
        WORD id = HIWORD(ev.mouseData);
        if (!(ev.flags & LLMHF_INJECTED) && (id == XBUTTON1 || id == XBUTTON2)) {
            physical[id-1] = w == WM_XBUTTONDOWN;
            WPARAM bits = (id == XBUTTON1 ? 1 : 0) | (w == WM_XBUTTONDOWN ? 2 : 0);
            if (PostMessageW(window, edge, bits, reinterpret_cast<LPARAM>(GetForegroundWindow()))) return 1;
        }
    }
    return CallNextHookEx(nullptr, code, w, l);
}

LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (registered && taskbar && msg==taskbar) {
        if (live && startMenuProcess(true)) return 0;
        prepareIcon(h,live);
        if (!Shell_NotifyIconW(NIM_ADD,&icon)) DestroyWindow(h);
        return 0;
    }
    switch (msg) {
    case changePause:
        reset();
        paused=w!=0;
        return paused ? 2 : 1;
    case readPause: return paused ? 2 : 1;
    case readyQuery: return mouse!=nullptr;
    case iconReady: registered=true; KillTimer(h,startDeadline); return 0;
    case reloadProfile:
        reset();
        return loadProfile(profile);
    case edge:
        if (live && !paused) {
            if (!SetTimer(h, timer, 16, nullptr)) { reset(); return 0; }
            bool back = (w & 1) != 0;
            if (count && owner != (back ? Action::rearUp : Action::frontUp)) return 0;
            engine.edge(back, (w & 2) != 0, GetTickCount64(), static_cast<Context>(l), emit,profile.doubleMs,profile.holdMs);
        }
        return 0;
    case WM_TIMER:
        if (w==startDeadline) { if (!registered) DestroyWindow(h); return 0; }
        if (w == stopProbe && !live) { DestroyWindow(h); return 0; }
        if (w == timer) {
            Tick now = GetTickCount64();
            engine.poll(now, emit);
            if ((owner==Action::rearUp && !physical[0]) || (owner==Action::frontUp && !physical[1])) {
                // The physical release may be queued. Release the output without sending a click.
                reset();
                return 0;
            }
            if (owner==Action::rearUp) engine.front = {};
            if (owner==Action::frontUp) engine.rear = {};
            if (count && (owner==Action::none || now - started >= 120000)) reset();
            if (!count && !engine.busy()) KillTimer(h,timer);

        }
        return 0;
    case WM_POWERBROADCAST:
        if (w == PBT_APMSUSPEND) reset();
        return TRUE;
    case WM_QUERYENDSESSION:
        reset();
        return TRUE;
    case tray:
        if (live && l==WM_LBUTTONUP) { reset(); openPanel(); return 0; }
        if (l==WM_RBUTTONUP) {
            reset();
            if (!live) DestroyWindow(h);
            else if (!startMenuProcess(false))
                MessageBoxW(h,L"菜单启动失败，请重新启动 MouseSidekick。",L"MouseSidekick",MB_ICONERROR);
        }
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}

BOOL CALLBACK findOld(HWND h, LPARAM result) {
    wchar_t name[64]{}, title[512]{};
    GetClassNameW(h, name, 64);
    if (lstrcmpiW(name, L"AutoHotkey") == 0) {
        GetWindowTextW(h, title, 512);
        if (wcsstr(title, L"MouseSidekick.ahk")) {
            *reinterpret_cast<bool*>(result) = true;
            return FALSE;
        }
    }
    return TRUE;
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR args, int) {
    bool test = lstrcmpW(args,L"--test-panel")==0;
    if (!initPath(test ? L"settings.test.dat" : L"Sidekick.dat")) return 8;
    if (test || lstrcmpW(args,L"--settings")==0) return panel(instance,test);
    if (!lstrcmpW(args,L"--menu")) return menuProcess(false);
    if (!lstrcmpW(args,L"--restore-tray")) return menuProcess(true);
    if (!*args || !lstrcmpW(args,L"--run")) {
        if (FindWindowW(className,windowTitle)) { openPanel(); return 0; }
        int result=launch(true);
        if (result==7 || result==10 || result==11 || result==12)
            MessageBoxW(nullptr,L"无法启动侧键服务或创建托盘图标。",L"MouseSidekick",MB_ICONERROR);
        return result;
    }
    if (!lstrcmpW(args,L"--probe")) return launch(false);
    live=!lstrcmpW(args,L"--worker");
    if (!live && lstrcmpW(args,L"--probe-worker")) return 1;
    // Restrict legacy extensions and IME only in this non-editing worker.
    PROCESS_MITIGATION_EXTENSION_POINT_DISABLE_POLICY policy{};
    policy.DisableExtensionPoints=1;
    SetProcessMitigationPolicy(ProcessExtensionPointDisablePolicy,&policy,sizeof(policy));
    ImmDisableIME(0);
    HANDLE guard = CreateMutexW(nullptr,FALSE,live ? L"Local\\MouseSidekickNativeV1" : L"Local\\MouseSidekickProbeV1");
    if (!guard || GetLastError() == ERROR_ALREADY_EXISTS) {
        if (live) openPanel();
        return 2;
    }
    bool old = false;
    if (live) {
        EnumWindows(findOld, reinterpret_cast<LPARAM>(&old));
        if (old) {
            MessageBoxW(nullptr,L"请先退出托盘中的 AutoHotkey 版 MouseSidekick，避免重复触发。",L"MouseSidekick",MB_ICONWARNING);
            return 3;
        }
        if (!loadProfile(profile)) { openPanel(); return 9; }
    }
    WNDCLASSW cls{};
    cls.hInstance = instance;
    cls.lpfnWndProc = proc;
    cls.lpszClassName = live ? className : probeClass;
    if (!RegisterClassW(&cls)) return 4;
    window = CreateWindowW(cls.lpszClassName, windowTitle, WS_POPUP, 0,0,0,0,
                           nullptr, nullptr, instance, nullptr);
    if (!window) return 5;
    taskbar = RegisterWindowMessageW(L"TaskbarCreated");
    prepareIcon(window,live,false);
    if (!SetTimer(window,startDeadline,8000,nullptr)) return 6;
    if (!live && !SetTimer(window, stopProbe, 18000, nullptr)) return 6;
    mouse = SetWindowsHookExW(WH_MOUSE_LL, onMouse, instance, 0);
    if (!mouse) return 7;
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) DispatchMessageW(&msg);
    UnhookWindowsHookEx(mouse);
    reset();
    Shell_NotifyIconW(NIM_DELETE, &icon);
    CloseHandle(guard);
    return 0;
}
