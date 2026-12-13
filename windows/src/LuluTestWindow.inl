// Only use messages from our own windows. Never inspect the text for badges.
static void showLocalPress(AppState& app, WPARAM wp, LPARAM lp) {
    if ((lp & (1LL<<30)) || app.passwordFocus.isPassword()) return;
    const UINT scan = (lp>>16)&255;
    auto key = mapRawInputKey((USHORT)scan,(lp & (1LL<<24))?RI_KEY_E0:0,(USHORT)wp);
    if (key == PhysicalKey::None) return;
    app.lastLocalPress = nowSeconds();
    app.physics.triggerKeyDown(key, app.settings, false, nullptr,
        app.settings.showKeyBadges ? layoutKeyBadge(key,scan) : std::wstring{});
    app.forceRedraw = true;
    app.nextFrameTime = 0;
}

// No edit control or text history in the test window.
static LRESULT CALLBACK luluTestProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    auto* app=g_app;
    if (!app) return DefWindowProcW(hwnd,msg,wp,lp);
    if (msg==WM_KEYDOWN) {
        if (wp==VK_ESCAPE) { DestroyWindow(hwnd); return 0; }
        showLocalPress(*app,wp,lp);
        return 0;
    }
    if (msg==WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC dc=BeginPaint(hwnd,&ps);
        RECT r{}; GetClientRect(hwnd,&r);
        FillRect(dc,&r,GetSysColorBrush(COLOR_WINDOW));
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,GetSysColor(COLOR_WINDOWTEXT));
        auto old=SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));
        const bool focused=GetFocus()==hwnd;
        r.top+=14;
        const wchar_t* prompt=app->settings.showKeyBadges ? L"按 A 或空格，看噜噜身旁的键帽" : L"请先右键噜噜，勾选「显示按键气泡」";
        DrawTextW(dc,focused?prompt:L"点击这里继续试键",-1,&r,DT_CENTER|DT_SINGLELINE);
        r.top+=28;
        DrawTextW(dc,L"只试按键，不保存文字。按 Esc 退出。",-1,&r,DT_CENTER|DT_SINGLELINE);
        SelectObject(dc,old);
        EndPaint(hwnd,&ps); return 0;
    }
    if(msg==WM_SETFOCUS || msg==WM_KILLFOCUS) InvalidateRect(hwnd,nullptr,FALSE);
    if(msg==WM_DESTROY) app->typingTest=nullptr;
    return DefWindowProcW(hwnd,msg,wp,lp);
}

static void showLuluTest(AppState& app) {
    if (!app.typingTest) {
        WNDCLASSW wc{};
        wc.lpszClassName=L"LuluKeyTest";
        wc.hInstance=GetModuleHandleW(nullptr);
        wc.lpfnWndProc=luluTestProc;
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        RegisterClassW(&wc);
        RECT pet=catCanvasRect(app.hwnd);
        MONITORINFO mon{sizeof(MONITORINFO)};
        GetMonitorInfoW(MonitorFromWindow(app.hwnd,MONITOR_DEFAULTTONEAREST),&mon);
        int x=pet.left-356;
        if(x<mon.rcWork.left) x=std::min(pet.right+8L,mon.rcWork.right-344L);
        int y=std::clamp(pet.top+65L,mon.rcWork.top,std::max(mon.rcWork.top,mon.rcWork.bottom-124L));
        app.typingTest=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,wc.lpszClassName,
            L"噜噜 · 按键测试",WS_CAPTION|WS_SYSMENU|WS_POPUP,
            x,y,344,124,nullptr,nullptr,wc.hInstance,nullptr);
    }
    if (app.typingTest) {
        ShowWindow(app.typingTest,SW_SHOW);
        SetForegroundWindow(app.typingTest);
        SetFocus(app.typingTest);
    }
}

// Optional scratchpad for desktops where only foreground keys are available.
// The native edit control owns the draft. Copy is always user-initiated.
static LRESULT CALLBACK luluNoteProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    AppState* app = g_app;
    if (!app) return DefWindowProcW(hwnd,msg,wp,lp);
    constexpr INT_PTR CopyAll = 101, Tip = 102;
    switch (msg) {
    case WM_CREATE: {
        app->noteEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
            0,0,0,0, hwnd, nullptr, nullptr, nullptr);
        HWND button = CreateWindowW(L"BUTTON", L"复制全文", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            0,0,0,0, hwnd, (HMENU)CopyAll, nullptr, nullptr);
        HWND hint = CreateWindowW(L"STATIC", L"临时草稿 · 关闭前请复制", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
            0,0,0,0, hwnd, (HMENU)Tip, nullptr, nullptr);
        if (!app->noteEdit || !button || !hint) return -1;
        NONCLIENTMETRICSW metrics{sizeof(metrics)};
        SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0);
        HFONT font = CreateFontIndirectW(&metrics.lfMessageFont);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)font);
        for (HWND control : {app->noteEdit,button,hint})
            SendMessageW(control, WM_SETFONT, (WPARAM)font, TRUE);
        SendMessageW(app->noteEdit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(8,8));
        SendMessageW(app->noteEdit, EM_SETLIMITTEXT, 1048576, 0);
        return 0;
    }
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize = {360,200};
        return 0;
    case WM_SIZE:
        if (wp != SIZE_MINIMIZED && app->noteEdit) {
            const int w = LOWORD(lp), h = HIWORD(lp);
            MoveWindow(app->noteEdit, 12,12,w-24,h-68,TRUE);
            MoveWindow(GetDlgItem(hwnd,Tip),12,h-46,w-132,32,TRUE);
            MoveWindow(GetDlgItem(hwnd,CopyAll),w-112,h-46,100,32,TRUE);
        }
        return 0;
    case WM_SETFOCUS:
        SetFocus(app->noteEdit);
        return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == CopyAll && HIWORD(wp) == BN_CLICKED) {
            HWND edit = app->noteEdit;
            DWORD start{}, end{};
            SendMessageW(edit, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            SendMessageW(edit, EM_SETSEL, 0, -1);
            SendMessageW(edit, WM_COPY, 0, 0);
            SendMessageW(edit, EM_SETSEL, start, end);
            SetFocus(edit);
        }
        return 0;
    case WM_CLOSE:
        if (GetWindowTextLengthW(app->noteEdit) > 0 &&
            MessageBoxW(hwnd,L"关闭后草稿会清空。确定关闭吗？",L"噜噜便签",
                        MB_ICONQUESTION | MB_YESNO | MB_DEFBUTTON2) != IDYES) return 0;
        DestroyWindow(hwnd);
        return 0;
    case WM_NCDESTROY:
        DeleteObject((HFONT)GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        app->noteEdit = app->note = nullptr;
        break;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}

static void showLuluNote(AppState& app) {
    if (!app.note) {
        WNDCLASSW wc{};
        wc.lpszClassName = L"LuluNote";
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpfnWndProc = luluNoteProc;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
        RegisterClassW(&wc);
        RECT pet = catCanvasRect(app.hwnd);
        MONITORINFO mon{sizeof(MONITORINFO)};
        GetMonitorInfoW(MonitorFromWindow(app.hwnd,MONITOR_DEFAULTTONEAREST),&mon);
        const RECT& work = mon.rcWork;
        const long w = std::min(480L,work.right-work.left);
        const long h = std::min(300L,work.bottom-work.top);
        const long x = pet.left-work.left >= w+12 ? pet.left-w-12 : std::min(pet.right+12,work.right-w);
        const long y = std::clamp(pet.top,work.top,work.bottom-h);
        app.note = CreateWindowExW(0,wc.lpszClassName,L"噜噜便签",WS_OVERLAPPEDWINDOW,
            x,y,w,h,nullptr,nullptr,wc.hInstance,nullptr);
    }
    if (app.note) {
        ShowWindow(app.note, IsIconic(app.note) ? SW_RESTORE : SW_SHOW);
        SetForegroundWindow(app.note);
        SetFocus(app.noteEdit);
    }
}
