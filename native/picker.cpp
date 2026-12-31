#include "picker.h"
#include <initializer_list>

namespace {
const wchar_t* label(unsigned k,wchar_t (&buf)[24]) {
    switch(k) {
        case VK_LCONTROL:return L"Ctrl"; case VK_RCONTROL:return L"右Ctrl";
        case VK_LSHIFT:return L"Shift"; case VK_RSHIFT:return L"右Shift";
        case VK_LMENU:return L"Alt"; case VK_RMENU:return L"右Alt";
        case VK_LWIN:return L"Win"; case VK_RWIN:return L"右Win";
        case VK_RETURN:return L"Enter"; case VK_BACK:return L"退格";
        case VK_DELETE:return L"Del"; case VK_XBUTTON1:return L"后侧键";
        case VK_XBUTTON2:return L"前侧键";
    }
    for (auto x:named) if (x.key==k) return x.name;
    if (k>=VK_F1 && k<=VK_F24) swprintf_s(buf,L"F%u",k-VK_F1+1);
    else if (k>=VK_NUMPAD0 && k<=VK_NUMPAD9) swprintf_s(buf,L"Num%u",k-VK_NUMPAD0);
    else { buf[0]=static_cast<wchar_t>(k); buf[1]=0; }
    return buf;
}
struct Picker {
    KeyChord original{}, selection{}, before{}, down{};
    bool recording{}, first{}, autoRecord{};
    int row{};
    HWND dialog{};
    WNDPROC previous{};
    HFONT keyFont{};
    void refresh(const wchar_t* hint=nullptr) {
        SetDlgItemTextW(dialog,505,hint ? hint : recording ?
            L"请同时按下需要的键，全部松开即完成。切换窗口取消录入。系统保留快捷键请用鼠标点选。" :
            L"点击切换选中状态，或先清空再选。点「录入组合键」后可直接按键，全部松开即完成。");
        SetDlgItemTextW(dialog,502,recording ? L"停止录入" : L"录入组合键");
        EnableWindow(GetDlgItem(dialog,IDOK),!recording);
        RedrawWindow(dialog,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
    }
    void start() {
        SetFocus(GetDlgItem(dialog,502));
        before=selection;
        down={};
        first=true;
        recording=true;
        refresh();
    }
    void cancel(const wchar_t* hint=L"已取消录入，保留之前的选择。") {
        if (!recording) return;
        recording=false;
        selection=before;
        down={};
        refresh(hint);
    }
    bool append(unsigned k) {
        if (!selection.add(k)) return false;
        // Modifiers must precede ordinary keys even if clicked last.
        if (modifier(k)) {
            unsigned i=0;
            while (selection.keys[i]!=k) ++i;
            while (i && !modifier(selection.keys[i-1])) {
                selection.keys[i]=selection.keys[i-1];
                selection.keys[--i]=k;
            }
        }
        return true;
    }
    void key(unsigned k,bool pressed) {
        if (!recording) return;
        if (pressed) {
            if (down.has(k)) return;
            if (first) { selection={}; first=false; }
            if (!allowed(k) || !k) { cancel(L"无法识别该按键，请用鼠标选键。"); return; }
            if (!down.add(k) || (!selection.has(k) && !append(k))) {
                cancel(L"组合最多支持 5 个键，已恢复原选择。"); return;
            }
        } else {
            down.remove(k);
            if (!first && !down.n) recording=false;
        }
        refresh();
    }
    void toggle(unsigned k) {
        cancel();
        if (selection.has(k)) selection.remove(k);
        else if (!append(k)) {
            refresh(L"最多选 5 个键，滚轮只能选一个方向。请先取消一个按键。"); return;
        }
        refresh();
    }
};
Picker* state(HWND h) { return reinterpret_cast<Picker*>(GetWindowLongPtrW(h,DWLP_USER)); }

// Only the focused Record button accepts key messages. No system-wide recorder.
LRESULT CALLBACK capture(HWND button,UINT msg,WPARAM w,LPARAM l) {
    Picker& p=*state(GetParent(button));
    if (p.recording) {
        if (msg==WM_GETDLGCODE) return DLGC_WANTALLKEYS;
        if (msg==WM_KILLFOCUS || msg==WM_CANCELMODE) p.cancel();
        if (msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN || msg==WM_KEYUP || msg==WM_SYSKEYUP) {
            bool ext=(l & 0x1000000)!=0;
            unsigned k=static_cast<unsigned>(w);
            if (k==VK_SHIFT) k=((l>>16)&255)==0x36 ? VK_RSHIFT : VK_LSHIFT;
            if (k==VK_CONTROL) k=ext ? VK_RCONTROL : VK_LCONTROL;
            if (k==VK_MENU) k=ext ? VK_RMENU : VK_LMENU;
            p.key(k,msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN);
            return 0;
        }
        if (msg==WM_CHAR || msg==WM_SYSCHAR) return 0;
    }
    return CallWindowProcW(p.previous,button,msg,w,l);
}

void layout(HWND h,Picker& p) {
    LOGFONTW lf{};
    GetObjectW(reinterpret_cast<HFONT>(SendMessageW(h,WM_GETFONT,0,0)),sizeof(lf),&lf);
    lf.lfHeight=MulDiv(lf.lfHeight,9,10);
    lf.lfWeight=FW_MEDIUM;
    p.keyFont=CreateFontIndirectW(&lf);
    auto key=[&](int x,int y,int width,unsigned k,const wchar_t* name=nullptr,int height=20) {
        wchar_t buf[24]{};
        RECT r{x,y,x+width,y+height};
        MapDialogRect(h,&r);
        HWND b=CreateWindowW(L"Button",name ? name : label(k,buf),WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,
            r.left,r.top,r.right-r.left,r.bottom-r.top,h,reinterpret_cast<HMENU>(static_cast<UINT_PTR>(1000+k)),
            GetModuleHandleW(nullptr),nullptr);
        SendMessageW(b,WM_SETFONT,reinterpret_cast<WPARAM>(p.keyFont),FALSE);
    };
    key(11,55,24,VK_ESCAPE);
    for (unsigned i=0;i<12;++i) key(43+static_cast<int>(i)*23+static_cast<int>(i/4)*7,55,21,VK_F1+i);
    key(338,55,25,VK_SNAPSHOT,L"Prt");
    key(365,55,24,VK_SCROLL,L"Scr");
    key(391,55,25,VK_PAUSE,L"Pause");
    auto letters=[&](int x,int y,const char* str) {
        for (;*str;++str,x+=21) key(x,y,19,static_cast<unsigned>(*str));
    };
    key(11,82,19,VK_OEM_3); letters(32,82,"1234567890");
    key(242,82,19,VK_OEM_MINUS); key(263,82,19,VK_OEM_PLUS); key(284,82,47,VK_BACK,L"Backspace");
    key(11,106,30,VK_TAB); letters(43,106,"QWERTYUIOP");
    key(253,106,19,VK_OEM_4); key(274,106,19,VK_OEM_6); key(295,106,36,VK_OEM_5);
    key(11,130,36,VK_CAPITAL,L"Caps"); letters(49,130,"ASDFGHJKL");
    key(238,130,19,VK_OEM_1); key(259,130,19,VK_OEM_7); key(280,130,51,VK_RETURN);
    key(11,154,47,VK_LSHIFT); letters(60,154,"ZXCVBNM");
    key(207,154,19,VK_OEM_COMMA); key(228,154,19,VK_OEM_PERIOD); key(249,154,19,VK_OEM_2);
    key(270,154,61,VK_RSHIFT);
    key(11,178,34,VK_LCONTROL); key(47,178,29,VK_LWIN); key(78,178,29,VK_LMENU);
    key(109,178,116,VK_SPACE); key(227,178,32,VK_RMENU); key(261,178,32,VK_RWIN); key(295,178,36,VK_RCONTROL);
    key(338,82,25,VK_INSERT,L"Ins"); key(365,82,24,VK_HOME); key(391,82,25,VK_PRIOR,L"PgUp");
    key(338,106,25,VK_DELETE); key(365,106,24,VK_END); key(391,106,25,VK_NEXT,L"PgDn");
    key(365,154,24,VK_UP); key(338,178,25,VK_LEFT); key(365,178,24,VK_DOWN); key(391,178,25,VK_RIGHT);
    key(434,55,30,VK_LBUTTON,L"左键",65); key(495,55,30,VK_RBUTTON,L"右键",65);
    key(466,55,27,wheelUp,L"滚 ↑"); key(466,77,27,VK_MBUTTON,L"中键",21); key(466,100,27,wheelDown,L"滚 ↓");
    key(434,124,39,VK_XBUTTON2,L"前侧键",29); key(434,156,39,VK_XBUTTON1,L"后侧键",29);
}

void more(Picker& p) {
    HMENU menu=CreatePopupMenu();
    if (!menu) return;
    for (unsigned k=1;k<wheelUp;++k) {
        if (!allowed(k) || GetDlgItem(p.dialog,1000+k)) continue;
        wchar_t text[24]{};
        AppendMenuW(menu,MF_STRING | (p.selection.has(k)?MF_CHECKED:0),k,label(k,text));
    }
    RECT r{};
    GetWindowRect(GetDlgItem(p.dialog,507),&r);
    int k=TrackPopupMenu(menu,TPM_RETURNCMD,r.left,r.bottom,0,p.dialog,nullptr);
    DestroyMenu(menu);
    if (k) p.toggle(static_cast<unsigned>(k));
}

void draw(Picker& p,const DRAWITEMSTRUCT& d) {
    const bool preview=d.CtlID==501;
    const unsigned k=preview ? 0 : d.CtlID-1000;
    const bool on=p.selection.has(k);
    HDC dc=d.hDC;
    int saved=SaveDC(dc);
    RECT r=d.rcItem;
    COLORREF bg=preview ? RGB(21,48,70) : on ? RGB(0,122,121) :
        (d.itemState & ODS_SELECTED) ? RGB(177,234,225) : modifier(k) || k>255 ? RGB(222,235,242) : RGB(255,255,255);
    SelectObject(dc,GetStockObject(DC_PEN));
    SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCPenColor(dc,preview||on ? bg : RGB(181,200,210));
    SetDCBrushColor(dc,bg);
    RoundRect(dc,0,0,r.right,r.bottom,9,9);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,preview ? RGB(155,251,219) : on ? RGB(255,255,255) : RGB(21,48,70));
    wchar_t buf[160]{};
    if (preview) {
        describe(p.selection,buf);
        if (p.recording && p.first) wcscpy_s(buf,L"●   等待按键…");
        r.left+=12;
        r.right-=8;
    } else {
        SelectObject(dc,p.keyFont);
        GetWindowTextW(d.hwndItem,buf,160);
    }
    DrawTextW(dc,buf,-1,&r,DT_NOPREFIX|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|(preview ? DT_LEFT : DT_CENTER));
    RestoreDC(dc,saved);
}

INT_PTR CALLBACK picker(HWND h,UINT msg,WPARAM w,LPARAM l) {
    if (msg==WM_INITDIALOG) {
        SetWindowLongPtrW(h,DWLP_USER,l);
        Picker& p=*state(h);
        p.dialog=h;
        p.selection=p.original;
        const wchar_t* names[]={L"前键单击",L"前键双击",L"前键长按",L"后键单击",L"后键双击",L"后键长按"};
        wchar_t caption[64]{};
        swprintf_s(caption,L"%s  ·  键盘与鼠标",names[p.row]);
        SetWindowTextW(h,caption);
        setWindowIcons(h);
        layout(h,p);
        p.previous=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(GetDlgItem(h,502),GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(capture)));
        p.refresh();
        if (p.autoRecord) PostMessageW(h,WM_COMMAND,502,0);
        return TRUE;
    }
    if (!state(h)) return FALSE;
    Picker& p=*state(h);
    switch(msg) {
    case WM_DRAWITEM:
        draw(p,*reinterpret_cast<DRAWITEMSTRUCT*>(l));
        return TRUE;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc=BeginPaint(h,&ps);
        RECT r{431,52,528,199};
        MapDialogRect(h,&r);
        SelectObject(dc,GetStockObject(DC_BRUSH));
        SelectObject(dc,GetStockObject(NULL_PEN));
        SetDCBrushColor(dc,RGB(211,226,232));
        RoundRect(dc,r.left,r.top,r.right,r.bottom,(r.right-r.left)/2,(r.right-r.left)/2);
        EndPaint(h,&ps);
        return TRUE;
    }
    case WM_ACTIVATE:
        if (LOWORD(w)==WA_INACTIVE) p.cancel();
        return FALSE;
    case WM_CLOSE: EndDialog(h,IDCANCEL); return TRUE;
    case WM_DESTROY:
        if (p.previous) SetWindowLongPtrW(GetDlgItem(h,502),GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(p.previous));
        DeleteObject(p.keyFont);
        return TRUE;
    case WM_COMMAND: {
        unsigned id=LOWORD(w);
        if (id==IDOK && !p.recording) EndDialog(h,IDOK);
        else if (id==IDCANCEL) EndDialog(h,IDCANCEL);
        else if (id==502) { if (p.recording) p.cancel(); else p.start(); }
        else if (id==507) more(p);
        else if (id==503 || id==504) { p.cancel(); p.selection=id==503 ? KeyChord{} : p.original; p.refresh(); }
        else if (id>1000 && id<=1000+wheelDown) p.toggle(id-1000);
        else return FALSE;
        return TRUE;
    }
    }
    return FALSE;
}
}

void describe(const KeyChord& c, wchar_t (&buf)[160]) {
    buf[0]=0;
    if (!c.n) wcscpy_s(buf,L"禁用");
    for (unsigned i=0;i<c.n;++i) {
        wchar_t tmp[24]{};
        if (i) wcscat_s(buf,L" + ");
        wcscat_s(buf,label(c.keys[i],tmp));
    }
}
bool choose(HWND parent,int row,Binding& b,bool record) {
    Picker p;
    p.row=row;
    p.original.load(b);
    p.autoRecord=record;
    if (DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(101),parent,picker,reinterpret_cast<LPARAM>(&p))!=IDOK)
        return false;
    b=p.selection.binding(b.hold);
    return true;
}
bool testPicker(HINSTANCE instance) {
    Picker p;
    HWND h=CreateDialogParamW(instance,MAKEINTRESOURCEW(101),nullptr,picker,reinterpret_cast<LPARAM>(&p));
    if (!h) return false;
    for (unsigned k : {unsigned('A'),unsigned('B'),unsigned(VK_MBUTTON)}) {
        if (!GetDlgItem(h,1000+k)) return false;
        SendMessageW(h,WM_COMMAND,1000+k,0);
    }
    if (p.selection.n!=3 || p.selection.keys[2]!=VK_MBUTTON) return false;
    p.toggle(VK_LSHIFT);
    p.toggle(VK_LCONTROL);
    if (p.selection.n!=5 || p.selection.keys[0]!=VK_LSHIFT || p.selection.keys[1]!=VK_LCONTROL) return false;
    p.toggle('Z');
    if (p.selection.n!=5 || p.selection.has('Z')) return false;
    HWND rec=GetDlgItem(h,502);
    p.start();
    SendMessageW(rec,WM_KEYDOWN,VK_CONTROL,0);
    SendMessageW(rec,WM_KEYDOWN,VK_SHIFT,0);
    SendMessageW(rec,WM_KEYDOWN,'S',0);
    SendMessageW(rec,WM_KEYDOWN,'S',0);
    SendMessageW(rec,WM_KEYUP,'S',0);
    SendMessageW(rec,WM_KEYUP,VK_SHIFT,0);
    SendMessageW(rec,WM_KEYUP,VK_CONTROL,0);
    if (p.recording || p.selection.n!=3 || !p.selection.has('S') || !p.selection.has(VK_LCONTROL)) return false;
    p.start();
    SendMessageW(rec,WM_SYSKEYDOWN,VK_MENU,0x1380000);
    SendMessageW(rec,WM_SYSKEYUP,VK_MENU,0x1380000);
    if (p.recording || p.selection.n!=1 || !p.selection.has(VK_RMENU)) return false;
    p.start();
    SendMessageW(rec,WM_KEYDOWN,'A',0);
    SendMessageW(h,WM_ACTIVATE,WA_INACTIVE,0);
    if (p.recording || !p.selection.has(VK_RMENU)) return false;
    for (unsigned k:{unsigned(VK_SPACE),unsigned(VK_RETURN),unsigned(VK_TAB),unsigned(VK_ESCAPE)}) {
        p.start();
        SendMessageW(rec,WM_KEYDOWN,k,0);
        SendMessageW(rec,WM_KEYUP,k,0);
        if (p.recording || p.selection.n!=1 || !p.selection.has(k)) return false;
    }
    DestroyWindow(h);
    return true;
}
