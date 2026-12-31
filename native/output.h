#pragma once
#include "bindings.h"

inline bool isMouse(unsigned vk) {
    return vk==VK_LBUTTON || vk==VK_MBUTTON || vk==VK_RBUTTON ||
           vk==VK_XBUTTON1 || vk==VK_XBUTTON2 || vk==wheelUp || vk==wheelDown;
}
inline INPUT input(unsigned vk,bool up) {
    INPUT e{};
    if (isMouse(vk)) {
        e.type = INPUT_MOUSE;
        switch (vk) {
        case VK_LBUTTON: e.mi.dwFlags = up ? MOUSEEVENTF_LEFTUP : MOUSEEVENTF_LEFTDOWN; break;
        case VK_RBUTTON: e.mi.dwFlags = up ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_RIGHTDOWN; break;
        case VK_MBUTTON: e.mi.dwFlags = up ? MOUSEEVENTF_MIDDLEUP : MOUSEEVENTF_MIDDLEDOWN; break;
        case VK_XBUTTON1: case VK_XBUTTON2:
            e.mi.dwFlags = up ? MOUSEEVENTF_XUP : MOUSEEVENTF_XDOWN;
            e.mi.mouseData = vk==VK_XBUTTON1 ? XBUTTON1 : XBUTTON2;
            break;
        default:
            e.mi.dwFlags = MOUSEEVENTF_WHEEL;
            e.mi.mouseData = static_cast<DWORD>(vk==wheelUp ? WHEEL_DELTA : -WHEEL_DELTA);
        }
    } else {
        e.type = INPUT_KEYBOARD;
        e.ki.wVk = static_cast<WORD>(vk);
        e.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk,MAPVK_VK_TO_VSC) & 255);
        bool ext = vk==VK_RMENU || vk==VK_RCONTROL || vk==VK_DIVIDE || vk==VK_NUMLOCK ||
                   vk==VK_SNAPSHOT || (vk>=VK_PRIOR && vk<=VK_DOWN) || vk==VK_INSERT ||
                   vk==VK_DELETE || vk==VK_LWIN || vk==VK_RWIN || vk>=VK_BROWSER_BACK && vk<=VK_MEDIA_PLAY_PAUSE;
        e.ki.dwFlags = (up ? KEYEVENTF_KEYUP : 0) | (ext ? KEYEVENTF_EXTENDEDKEY : 0);
    }
    return e;
}

// Up to five simultaneous inputs. Release in reverse order.
struct Sequence {
    unsigned keys[5]{};
    INPUT events[10]{};
    unsigned downs{}, total{};
    bool wheel{};
    explicit Sequence(Binding b) {
        KeyChord c;
        if (!b.key || !c.load(b)) return;
        downs=c.n;
        for (unsigned i=0;i<downs;++i) keys[i]=c.keys[i];
        wheel = b.key >= wheelUp;
        for (unsigned i=0;i<downs;++i) events[total++] = input(keys[i],false);
        if (!b.hold)
            for (unsigned i=downs-(wheel ? 1 : 0);i>0;--i) events[total++] = input(keys[i-1],true);
    }
    unsigned outstanding(unsigned sent) const {
        if (sent < downs) return sent;
        return downs - (wheel ? 1 : 0) - (sent-downs);
    }
};
