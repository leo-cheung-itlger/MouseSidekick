#include "picker.h"
#include "startup.h"
#include <utility>

namespace {
constexpr wchar_t title[]=L"MouseSidekick  ·  侧键设置";
Profile current;
bool general,autoStart;
startup::State initial;
HFONT body,medium,brand,caption;
HICON logo;
constexpr COLORREF canvas=RGB(244,246,249), ink=RGB(22,39,62), muted=RGB(82,99,120);
constexpr COLORREF teal=RGB(0,111,107), tint=RGB(219,244,238), paper=RGB(255,255,255);
constexpr COLORREF border=RGB(213,222,232);
constexpr int mappingIds[]={610,611,612,613,614,615,200,201,202,203,204,205,342,345,401};

void invalidate(HWND h,int id) { InvalidateRect(GetDlgItem(h,id),nullptr,TRUE); }
void row(HWND h,int i,Binding b) {
    current.rows[i]=b;
    KeyChord chord;
    chord.load(b);
    wchar_t buf[160]{};
    describe(chord,buf);
    SetDlgItemTextW(h,200+i,buf);
    invalidate(h,200+i);
    if (i%3==2) {
        EnableWindow(GetDlgItem(h,340+i),b.key && b.key<wheelUp);
        invalidate(h,340+i);
    }
}
void show(HWND h,Profile p) {
    for (int i=0;i<6;++i) row(h,i,p.rows[i]);
}
void page(HWND h,bool settings) {
    general=settings;
    bool visible=IsWindowVisible(h)!=FALSE;
    if (visible) SendMessageW(h,WM_SETREDRAW,FALSE,0);
    for (int id:mappingIds) ShowWindow(GetDlgItem(h,id),settings ? SW_HIDE : SW_SHOWNA);
    for (int id=620;id<=626;++id) ShowWindow(GetDlgItem(h,id),settings ? SW_SHOWNA : SW_HIDE);
    SetDlgItemTextW(h,400,settings ? L"重置时间" : L"恢复默认");
    if (visible) SendMessageW(h,WM_SETREDRAW,TRUE,0);
    RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
void times(HWND h,const Profile& p) {
    SetDlgItemInt(h,623,p.doubleMs,FALSE);
    SetDlgItemInt(h,624,p.holdMs,FALSE);
}
Profile read(HWND h) {
    Profile p=current;
    p.doubleMs=GetDlgItemInt(h,623,nullptr,FALSE);
    p.holdMs=GetDlgItemInt(h,624,nullptr,FALSE);
    return p;
}
void box(HDC dc,RECT r,COLORREF fill,COLORREF edge,int radius) {
    SelectObject(dc,GetStockObject(DC_BRUSH));
    SelectObject(dc,GetStockObject(DC_PEN));
    SetDCBrushColor(dc,fill);
    SetDCPenColor(dc,edge);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);
}
void text(HDC dc,RECT r,const wchar_t* str,HFONT font,COLORREF color,UINT align=DT_CENTER) {
    SelectObject(dc,font);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,color);
    DrawTextW(dc,str,-1,&r,DT_NOPREFIX|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|align);
}
void toggle(HDC dc,int x,int y,int height,bool on,bool enabled=true) {
    COLORREF c=!enabled ? border : on ? teal : RGB(143,159,178);
    box(dc,{x,y,x+2*height,y+height},c,c,height);
    int k=x+(on?height:0)+2;
    SetDCBrushColor(dc,paper);
    SetDCPenColor(dc,paper);
    Ellipse(dc,k,y+2,k+height-4,y+height-2);
}
const wchar_t* meaning(Binding b) {
    KeyChord c;
    c.load(b);
    if (c.n==2 && c.keys[0]==VK_LCONTROL) {
        switch(b.key) {
            case 'C': return L"复制";
            case 'V': return L"粘贴";
            case 'X': return L"剪切";
            case 'Z': return L"撤销";
            case 'A': return L"全选";
            case 'S': return L"保存";
        }
    }
    if (c.n==1) {
        if (b.key==VK_BACK) return L"退格";
        if (b.key==VK_RETURN) return L"回车";
        if (b.key==VK_RMENU && b.hold) return L"按住说话";
        return L"单键";
    }
    return c.n ? L"组合键" : L"点击设置";
}
void draw(const DRAWITEMSTRUCT& d) {
    int id=static_cast<int>(d.CtlID);
    HDC dc=d.hDC;
    int saved=SaveDC(dc);
    RECT r=d.rcItem;
    int w=r.right,h=r.bottom;
    wchar_t str[160]{};
    GetWindowTextW(d.hwndItem,str,160);
    bool pressed=(d.itemState & ODS_SELECTED)!=0;
    bool enabled=!(d.itemState & ODS_DISABLED);
    bool white=id==600 || id==601 || id==602 || id==400 || id==IDOK || id==IDCANCEL;
    bool focused=(d.itemState & ODS_FOCUS) && !(d.itemState & ODS_NOFOCUSRECT);
    COLORREF base=white ? paper : canvas;
    SetDCBrushColor(dc,base);
    FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    if (id==600) {
        int n=h*4/5;
        DrawIconEx(dc,2,(h-n)/2,logo,n,n,0,nullptr,DI_NORMAL);
        text(dc,{n+12,0,w,h},L"MouseSidekick",brand,ink,DT_LEFT);
    } else if (id==601 || id==602) {
        bool active=general==(id==602);
        if (active || pressed) box(dc,r,tint,tint,14);
        text(dc,r,str,medium,active ? teal : muted);
    } else if (id==610 || id==611) {
        int x=w/2-h*3/2;
        box(dc,{x,2,x+h*2/3,h-2},ink,ink,h*2/3);
        int y=id==610 ? h/4 : h/2;
        box(dc,{x-2,y,x+4,y+h/4},RGB(255,143,35),RGB(255,143,35),3);
        text(dc,{h,0,w,h},str,medium,ink);
    } else if (id>=200 && id<=205) {
        auto b=current.rows[id-200];
        box(dc,r,pressed ? tint : paper,focused ? teal : border,15);
        KeyChord c;
        c.load(b);
        const wchar_t* label=c.n==1 && b.key==VK_BACK ? L"Backspace" :
                             c.n==1 && b.key==VK_RMENU ? L"右 Alt" : str;
        text(dc,{8,3,w-8,h*3/5},label,medium,b.key ? ink : muted);
        text(dc,{6,h/2,w-6,h-4},meaning(b),caption,b.hold ? teal : muted);
    } else if (id==342 || id==345) {
        int n=h*9/20;
        int x=w/2-n*3;
        bool on=current.rows[id-340].hold;
        toggle(dc,x,(h-n)/2,n,on,enabled);
        text(dc,{2*n+6,0,w,h},str,caption,enabled ? (on ? teal : muted) : RGB(145,157,169));
    } else if (id>=620 && id<=622) {
        box(dc,r,paper,border,15);
        int left=h/5;
        text(dc,{left,4,w/2,h*3/5},str,medium,ink,DT_LEFT);
        const wchar_t* note=id==621 ? L"单击等待时间，100–1000 毫秒" :
            id==622 ? L"按住多久触发，250–3000 毫秒" :
            initial==startup::State::conflict ? L"已有同名启动项，已保留原设置" :
            !enabled ? L"无法读取启动项" : L"登录当前 Windows 账户后在托盘运行";
        text(dc,{left,h/2,w*3/4,h-5},note,caption,muted,DT_LEFT);
        if (id==620) toggle(dc,w-h,(h-h/4)/2,h/4,autoStart,enabled);
        else text(dc,{w*87/100,0,w,h},L"毫秒",body,muted);
    } else if (id==IDOK) {
        box(dc,r,pressed ? ink : teal,teal,13);
        text(dc,r,str,medium,paper);
    } else if (id==615 || id==625 || id==626) {
        r.left+=3;
        text(dc,r,str,id==615 ? caption : medium,muted,DT_LEFT);
    } else {
        if (pressed) box(dc,r,tint,tint,12);
        text(dc,r,str,(id>=612 && id<=614) ? medium : body,id==401 ? teal : muted);
    }
    if (focused) { InflateRect(&r,-3,-3); DrawFocusRect(dc,&r); }
    RestoreDC(dc,saved);
}

void apply(HWND h) {
    auto p=read(h);
    if (!p.validTiming()) {
        page(h,true);
        bool dbl=p.doubleMs<100 || p.doubleMs>1000;
        MessageBoxW(h,dbl ? L"双击间隔请输入 100 到 1000 毫秒。" : L"长按时间请输入 250 到 3000 毫秒。",
                    title,MB_ICONWARNING);
        SetFocus(GetDlgItem(h,dbl ? 623 : 624));
        return;
    }
    bool original=initial==startup::State::on;
    bool changed=original!=autoStart;
    if (changed && !startup::change(autoStart)) {
        MessageBoxW(h,L"无法更新当前用户的启动项。请检查写入权限或同名启动项。",title,MB_ICONERROR);
        return;
    }
    if (!saveProfile(p)) {
        bool reverted=!changed || startup::change(original);
        MessageBoxW(h,reverted ? L"未能写入配置，原设置保留。" :
            L"配置保存失败，开机自启动也未能还原，请重新打开设置核对。",title,MB_ICONERROR);
        return;
    }
    HWND owner=FindWindowW(className,nullptr);
    if (owner) {
        DWORD_PTR ok=0;
        if (!SendMessageTimeoutW(owner,reloadProfile,0,0,SMTO_ABORTIFHUNG,1500,&ok) || !ok)
            MessageBoxW(h,L"配置已保存，后台未确认加载。请重启 MouseSidekick。",title,MB_ICONWARNING);
    } else MessageBoxW(h,L"配置已保存，下次启动时生效。",title,MB_OK);
    EndDialog(h,0);
}
INT_PTR CALLBACK dialog(HWND h,UINT msg,WPARAM w,LPARAM l) {
    if (msg==WM_INITDIALOG) {
        setWindowIcons(h);
        LOGFONTW lf{};
        body=reinterpret_cast<HFONT>(SendMessageW(h,WM_GETFONT,0,0));
        GetObjectW(body,sizeof(lf),&lf);
        int height=lf.lfHeight;
        lf.lfHeight=MulDiv(height,9,10);
        caption=CreateFontIndirectW(&lf);
        lf.lfHeight=MulDiv(height,11,10);
        lf.lfWeight=FW_SEMIBOLD;
        medium=CreateFontIndirectW(&lf);
        lf.lfHeight=MulDiv(height,14,10);
        brand=CreateFontIndirectW(&lf);
        logo=appIcon(SM_CXICON);
        initial=startup::read();
        autoStart=initial==startup::State::on;
        EnableWindow(GetDlgItem(h,620),initial==startup::State::off || autoStart);
        for (int id:{623,624}) SendDlgItemMessageW(h,id,EM_SETLIMITTEXT,5,0);
        times(h,current);
        show(h,current);
        general=false;
        return TRUE;
    }
    if (msg==WM_SETCURSOR && LOWORD(l)==HTCLIENT) {
        HWND child=reinterpret_cast<HWND>(w);
        int id=GetDlgCtrlID(child);
        if (child!=h && IsWindowEnabled(child) &&
            ((id>=200 && id<=205) || id==620 || id==342 || id==345 || id==601 || id==602 ||
             id==IDOK || id==IDCANCEL || id==400 || id==401)) {
            SetCursor(LoadCursorW(nullptr,IDC_HAND));
            return TRUE;
        }
    }
    if (msg==WM_ERASEBKGND) {
        HDC dc=reinterpret_cast<HDC>(w);
        RECT r{};
        GetClientRect(h,&r);
        FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
        r.top=r.bottom*37/253;
        r.bottom=r.bottom*219/253;
        SetDCBrushColor(dc,canvas);
        FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        return TRUE;
    }
    if (msg==WM_DRAWITEM) { draw(*reinterpret_cast<DRAWITEMSTRUCT*>(l)); return TRUE; }
    if (msg==WM_DESTROY) {
        DeleteObject(brand); DeleteObject(medium); DeleteObject(caption); DestroyIcon(logo);
        return TRUE;
    }
    if (msg==WM_CLOSE) { EndDialog(h,0); return TRUE; }
    if (msg!=WM_COMMAND || HIWORD(w)!=BN_CLICKED) return FALSE;
    int id=LOWORD(w);
    if (id==601 || id==602) { page(h,id==602); return TRUE; }
    if (id>=200 && id<=205) {
        int i=id-200;
        Binding b=current.rows[i];
        if (choose(h,i,b,false)) row(h,i,b);
        return TRUE;
    }
    if (id==342 || id==345) {
        int i=id-340;
        auto b=current.rows[i];
        if (b.key && b.key<wheelUp) { b.hold=!b.hold; row(h,i,b); }
        return TRUE;
    }
    if (id==620 && IsWindowEnabled(GetDlgItem(h,id))) {
        autoStart=!autoStart;
        invalidate(h,id);
        return TRUE;
    }
    if (id==400) {
        if (general) times(h,Profile{});
        else show(h,Profile{});
        return TRUE;
    }
    if (id==401) {
        Profile p=current;
        for (int i=0;i<3;++i) std::swap(p.rows[i],p.rows[i+3]);
        show(h,p);
        return TRUE;
    }
    if (id==IDOK) { apply(h); return TRUE; }
    if (id==IDCANCEL) { EndDialog(h,0); return TRUE; }
    return FALSE;
}
}

void openPanel() {
    if (HWND h = FindWindowW(L"#32770",title)) {
        ShowWindow(h,SW_RESTORE);
        SetForegroundWindow(GetLastActivePopup(h));
        return;
    }
    wchar_t path[MAX_PATH]{}, line[MAX_PATH+32]{};
    if (GetModuleFileNameW(nullptr,path,MAX_PATH) >= MAX_PATH) return;
    swprintf_s(line,L"\"%s\" --settings",path);
    STARTUPINFOW startup{sizeof(STARTUPINFOW)};
    PROCESS_INFORMATION process{};
    if (CreateProcessW(path,line,nullptr,nullptr,FALSE,0,nullptr,nullptr,&startup,&process)) {
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
}

int panel(HINSTANCE instance,bool test) {
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);
    if (test) {
        DiskProfile old;
        old.rows[0]='C' | (ctrl<<9);
        old.rows[5]=VK_RMENU | 8192;
        HANDLE f=CreateFileW(configPath,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (f==INVALID_HANDLE_VALUE) return 27;
        DWORD bytes=0;
        bool wrote=WriteFile(f,&old,sizeof(old),&bytes,nullptr) && bytes==sizeof(old);
        CloseHandle(f);
        Profile legacy;
        if (!wrote || !loadProfile(legacy) || legacy.rows[0].mods!=ctrl || legacy.rows[0].key!='C' ||
            !legacy.rows[5].hold || legacy.rows[5].key!=VK_RMENU) return 28;
        DiskChords v2;
        v2.keys[0][0]=VK_LCONTROL;
        v2.keys[0][1]='C';
        v2.keys[5][0]=VK_RMENU;
        v2.holds[5]=1;
        f=CreateFileW(configPath,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (f==INVALID_HANDLE_VALUE) return 38;
        wrote=WriteFile(f,&v2,sizeof(v2),&bytes,nullptr) && bytes==sizeof(v2);
        CloseHandle(f);
        if (!wrote || !loadProfile(legacy) || legacy.rows[0].prefix[0]!=VK_LCONTROL ||
            legacy.rows[0].key!='C' || !legacy.rows[5].hold || legacy.holdMs!=550) return 39;
        for (int n : {16,20,24,32,40,48,64,96,128,256}) {
            auto image=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(1),IMAGE_ICON,n,n,0));
            if (!image) return 29;
            DestroyIcon(image);
        }
        if (!testPicker(instance)) return 26;
        HWND h = CreateDialogW(instance,MAKEINTRESOURCEW(100),nullptr,dialog);
        if (!h) return 21;
        if (!startup::test()) return 30;
        auto defaults = read(h);
        if (!defaults.validTiming() || defaults.doubleMs!=300 || defaults.holdMs!=550) return 31;
        SendMessageW(h,WM_COMMAND,602,0);
        for (int id:{623,624}) {
            RECT rect{};
            GetWindowRect(GetDlgItem(h,id),&rect);
            POINT center{(rect.left+rect.right)/2,(rect.top+rect.bottom)/2};
            ScreenToClient(h,&center);
            if (ChildWindowFromPointEx(h,center,CWP_SKIPINVISIBLE)!=GetDlgItem(h,id)) return 43;
        }
        bool startBefore=autoStart;
        SendMessageW(h,WM_COMMAND,620,0);
        if (IsWindowEnabled(GetDlgItem(h,620)) && autoStart==startBefore) return 40;
        SendMessageW(h,WM_COMMAND,620,0);
        if (autoStart!=startBefore || startup::read()!=initial) return 41;
        if (!general || (GetWindowLongPtrW(GetDlgItem(h,200),GWL_STYLE)&WS_VISIBLE)) return 32;
        SetDlgItemInt(h,623,50,FALSE);
        if (read(h).validTiming()) return 33;
        SendMessageW(h,WM_COMMAND,400,0);
        if (read(h).doubleMs!=300 || read(h).holdMs!=550) return 42;
        SetDlgItemInt(h,623,180,FALSE);
        SetDlgItemInt(h,624,810,FALSE);
        SendMessageW(h,WM_COMMAND,601,0);
        if (general || read(h).doubleMs!=180 || read(h).holdMs!=810) return 34;
        SendMessageW(h,WM_COMMAND,345,0);
        if (read(h).rows[5].hold) return 35;
        SendMessageW(h,WM_COMMAND,345,0);
        for (int i=0;i<6;++i) {
            auto a = defaults.rows[i], b = Profile{}.rows[i];
            if (a.key!=b.key || a.mods!=b.mods || a.hold!=b.hold) return 22;
        }
        for (unsigned k=0;k<=wheelDown;++k) {
            if (!allowed(k)) continue;
            Profile p;
            p.rows[2] = {k,k ? (15u & ~modifier(k)) : 0u,k>0 && k<wheelUp};
            show(h,p);
            Binding b = read(h).rows[2];
            if (b.key!=k || b.mods!=p.rows[2].mods || b.hold!=p.rows[2].hold) return 23;
        }
        SendMessageW(h,WM_COMMAND,400,0);
        SendMessageW(h,WM_COMMAND,401,0);
        Profile p = read(h);
        DestroyWindow(h);
        if (p.rows[2].key!=VK_RMENU || !p.rows[2].hold || p.rows[5].key!=VK_BACK) return 24;
        if (p.doubleMs!=180 || p.holdMs!=810) return 36;
        p.rows[1]={VK_MBUTTON,0,false,{'A','B'}};
        if (!saveProfile(p) || !loadProfile(current) || current.rows[2].key!=VK_RMENU ||
            !current.rows[2].hold || current.rows[0].prefix[0]!=VK_LCONTROL || current.rows[1].prefix[1]!='B' || current.rows[1].key!=VK_MBUTTON) return 25;
        if (current.doubleMs!=180 || current.holdMs!=810) return 37;
        return 0;
    }
    HANDLE mutex = CreateMutexW(nullptr,FALSE,L"Local\\MouseSidekickSettingsV1");
    if (!mutex || GetLastError()==ERROR_ALREADY_EXISTS) {
        if (HWND existing=FindWindowW(L"#32770",title)) {
            ShowWindow(existing,SW_RESTORE);
            SetForegroundWindow(GetLastActivePopup(existing));
        }
        return 0;
    }
    if (!loadProfile(current)) {
        MessageBoxW(nullptr,L"配置无法读取，面板显示默认值。取消可保留原文件。",title,MB_ICONWARNING);
    }
    return static_cast<int>(DialogBoxW(instance,MAKEINTRESOURCEW(100),nullptr,dialog));
}
