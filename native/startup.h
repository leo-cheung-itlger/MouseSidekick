#pragma once
#include <windows.h>
#include <cwchar>

namespace startup {
constexpr wchar_t path[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t name[]=L"MouseSidekick";
enum class State { off, on, conflict, unavailable };

inline bool command(wchar_t (&line)[MAX_PATH+16]) {
    wchar_t exe[MAX_PATH]{};
    DWORD n=GetModuleFileNameW(nullptr,exe,MAX_PATH);
    if (!n || n>=MAX_PATH) return false;
    int size=swprintf_s(line,L"\"%s\" --run",exe);
    return size>0 && size<=260;
}
inline State inspect(HKEY key) {
    wchar_t expected[MAX_PATH+16]{}, value[MAX_PATH+16]{};
    if (!command(expected)) return State::unavailable;
    DWORD size=sizeof(value),type=0;
    auto rc=RegQueryValueExW(key,name,nullptr,&type,reinterpret_cast<BYTE*>(value),&size);
    if (rc==ERROR_FILE_NOT_FOUND) return State::off;
    if (rc!=ERROR_SUCCESS) return State::unavailable;
    if (type!=REG_SZ || size!=(wcslen(expected)+1)*sizeof(wchar_t) ||
        value[size/sizeof(wchar_t)-1]!=0 || lstrcmpiW(value,expected)) return State::conflict;
    return State::on;
}
inline State read() {
    HKEY key{};
    auto rc=RegOpenKeyExW(HKEY_CURRENT_USER,path,0,KEY_QUERY_VALUE,&key);
    if (rc==ERROR_FILE_NOT_FOUND) return State::off;
    if (rc!=ERROR_SUCCESS) return State::unavailable;
    State state=inspect(key);
    RegCloseKey(key);
    return state;
}
inline bool set(HKEY key,bool enable) {
    State state=inspect(key);
    if (state!=State::on && state!=State::off) return false;
    if ((state==State::on)==enable) return true;
    wchar_t value[MAX_PATH+16]{};
    if (!command(value)) return false;
    auto rc=enable ? RegSetValueExW(key,name,0,REG_SZ,reinterpret_cast<const BYTE*>(value),
                           static_cast<DWORD>((wcslen(value)+1)*sizeof(wchar_t)))
                   : RegDeleteValueW(key,name);
    return rc==ERROR_SUCCESS && inspect(key)==(enable ? State::on : State::off);
}
inline bool change(bool enable) {
    HKEY key{};
    if (RegCreateKeyExW(HKEY_CURRENT_USER,path,0,nullptr,0,KEY_QUERY_VALUE|KEY_SET_VALUE,
                        nullptr,&key,nullptr)!=ERROR_SUCCESS) return false;
    bool ok=set(key,enable);
    RegCloseKey(key);
    return ok;
}

// Exercise the same value operations under an isolated, volatile non-Run key.
inline bool test() {
    wchar_t scratch[128]{};
    swprintf_s(scratch,L"Software\\MouseSidekickTest-%lu-%llu",GetCurrentProcessId(),GetTickCount64());
    HKEY key{};
    DWORD created=0;
    if (RegCreateKeyExW(HKEY_CURRENT_USER,scratch,0,nullptr,REG_OPTION_VOLATILE,KEY_QUERY_VALUE|KEY_SET_VALUE,
                        nullptr,&key,&created)!=ERROR_SUCCESS) return false;
    if (created!=REG_CREATED_NEW_KEY) { RegCloseKey(key); return false; }
    const wchar_t unrelated[]=L"unrelated";
    bool ok=inspect(key)==State::off && set(key,true) && inspect(key)==State::on &&
        set(key,false) && inspect(key)==State::off &&
        RegSetValueExW(key,name,0,REG_SZ,reinterpret_cast<const BYTE*>(unrelated),sizeof(unrelated))==ERROR_SUCCESS &&
        !set(key,true) && !set(key,false) && inspect(key)==State::conflict;
    RegCloseKey(key);
    return RegDeleteKeyW(HKEY_CURRENT_USER,scratch)==ERROR_SUCCESS && ok;
}
}