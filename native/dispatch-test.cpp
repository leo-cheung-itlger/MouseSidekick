// Exercise the production dispatch paths with no real hooks or injected input.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <cassert>
#include <cstdio>
static INPUT recorded[64]{};
static unsigned used{}, limit = 10;
static UINT fakeSend(UINT n,INPUT* in,int) {
    UINT actual = n<limit ? n : limit;
    limit = 10;
    for (UINT i=0;i<actual;++i) {
        assert(used<64);
        recorded[used++] = in[i];
    }
    return actual;
}
#define SendInput fakeSend
#define GetForegroundWindow() reinterpret_cast<HWND>(42)
#define GetAsyncKeyState(vk) ((void)(vk),0)
#define SetWindowsHookExW(...) reinterpret_cast<HHOOK>(1)
#define UnhookWindowsHookEx(hook) ((void)(hook))
#include "main.cpp"
void openPanel() {}
int panel(HINSTANCE,bool) { return 1; }

int main() {
    live = true;
    physical[0] = true;
    physical[1] = true;
    emit(Action::rearHold,41);
    assert(!used);
    emit(Action::rearHold,42);
    assert(count==1 && used==1 && recorded[0].ki.wVk==VK_RMENU);
    emit(Action::frontSingle,42);
    emit(Action::frontUp,42);
    assert(used==1 && count==1);
    emit(Action::rearUp,43);
    assert(!count && used==2 && recorded[1].ki.wVk==VK_RMENU &&
        (recorded[1].ki.dwFlags & KEYEVENTF_KEYUP));
    reset();
    assert(used==2);
    emit(Action::rearHold,42);
    relinquish(VK_RMENU);
    reset();
    assert(!count && used==3);
    profile.rows[2] = {'S',ctrl|shift,true};
    emit(Action::frontHold,42);
    assert(count==3 && used==6);
    reset();
    assert(!count && used==9 && recorded[6].ki.wVk=='S' && recorded[8].ki.wVk==VK_LCONTROL);
    limit = 1;
    emit(Action::frontSingle,42);
    assert(!count && used==11 && recorded[10].ki.wVk==VK_LCONTROL &&
        (recorded[10].ki.dwFlags & KEYEVENTF_KEYUP));
    profile.rows[1] = {VK_MBUTTON,0,false};
    emit(Action::frontDouble,42);
    assert(used==13 && recorded[11].mi.dwFlags==MOUSEEVENTF_MIDDLEDOWN &&
        recorded[12].mi.dwFlags==MOUSEEVENTF_MIDDLEUP);
    paused = true;
    emit(Action::rearDouble,42);
    assert(used==13);
    paused=false;
    profile.rows[5]={'C',0,true,{'A','B'}};
    emit(Action::rearHold,42);
    assert(count==3 && recorded[13].ki.wVk=='A' && recorded[15].ki.wVk=='C');
    emit(Action::rearUp,42);
    assert(!count && recorded[16].ki.wVk=='C' && recorded[18].ki.wVk=='A');
    puts("PASS: mock dispatch, right Alt, focus, overlap, release, partial writes and pause");
}
