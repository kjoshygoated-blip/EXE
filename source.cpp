#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commdlg.h>
#include <string>
#include <cwchar>

#pragma comment(lib, "Comdlg32.lib")

static HWND g_chat, g_input, g_send, g_attach, g_mode, g_connection, g_status;
static HFONT g_font = nullptr;
static HBRUSH g_background = nullptr;
static const COLORREF BG = RGB(16, 20, 30);
static const COLORREF PANEL = RGB(24, 30, 44);
static const COLORREF TEXT = RGB(235, 240, 250);
static const COLORREF MUTED = RGB(150, 163, 185);
static const COLORREF BLUE = RGB(65, 130, 255);

static void AppendChat(const std::wstring& line) {
    int end = GetWindowTextLengthW(g_chat);
    SendMessageW(g_chat, EM_SETSEL, end, end);
    SendMessageW(g_chat, EM_REPLACESEL, FALSE, (LPARAM)line.c_str());
    SendMessageW(g_chat, EM_SCROLLCARET, 0, 0);
}

static void SendMessageToChat() {
    int len = GetWindowTextLengthW(g_input);
    if (len <= 0) return;
    std::wstring message((size_t)len + 1, L'\0');
    GetWindowTextW(g_input, message.data(), len + 1);
    message.resize((size_t)len);
    if (message.find_first_not_of(L" \t\r\n") == std::wstring::npos) return;

    AppendChat(L"You\r\n" + message + L"\r\n\r\n");
    AppendChat(L"PromptBox\r\nThis is the interface preview. Connect an AI service later to generate real answers.\r\n\r\n");
    SetWindowTextW(g_input, L"");
}

static void AttachFile(HWND owner) {
    wchar_t path[MAX_PATH] = L"";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"All files\0*.*\0Text files\0*.txt;*.md;*.cpp;*.h\0\0";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        const wchar_t* name = wcsrchr(path, L'\\');
        name = name ? name + 1 : path;
        SetWindowTextW(g_status, (std::wstring(L"Attached: ") + name).c_str());
    }
}

static void SetDarkEditColors(HDC dc) {
    SetTextColor(dc, TEXT);
    SetBkColor(dc, PANEL);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_font = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

        g_chat = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"PromptBox\r\nYour chat workspace is ready. This build is a UI demo; AI generation is not connected yet.\r\n\r\n",
            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
            24, 78, 692, 330, hwnd, (HMENU)101, nullptr, nullptr);

        g_input = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL,
            24, 426, 520, 66, hwnd, (HMENU)102, nullptr, nullptr);

        g_send = CreateWindowW(L"BUTTON", L"Send",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            558, 426, 158, 34, hwnd, (HMENU)103, nullptr, nullptr);

        g_attach = CreateWindowW(L"BUTTON", L"Attach file",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            558, 466, 158, 26, hwnd, (HMENU)104, nullptr, nullptr);

        g_mode = CreateWindowW(L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
            24, 40, 150, 180, hwnd, (HMENU)105, nullptr, nullptr);
        SendMessageW(g_mode, CB_ADDSTRING, 0, (LPARAM)L"Auto mode");
        SendMessageW(g_mode, CB_ADDSTRING, 0, (LPARAM)L"Fast mode");
        SendMessageW(g_mode, CB_ADDSTRING, 0, (LPARAM)L"Quality mode");
        SendMessageW(g_mode, CB_SETCURSEL, 0, 0);

        g_connection = CreateWindowW(L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
            190, 40, 170, 180, hwnd, (HMENU)106, nullptr, nullptr);
        SendMessageW(g_connection, CB_ADDSTRING, 0, (LPARAM)L"Not connected");
        SendMessageW(g_connection, CB_ADDSTRING, 0, (LPARAM)L"Studio");
        SendMessageW(g_connection, CB_ADDSTRING, 0, (LPARAM)L"Game");
        SendMessageW(g_connection, CB_ADDSTRING, 0, (LPARAM)L"Server");
        SendMessageW(g_connection, CB_SETCURSEL, 0, 0);

        g_status = CreateWindowW(L"STATIC", L"Demo interface • AI not connected",
            WS_CHILD | WS_VISIBLE,
            378, 43, 338, 24, hwnd, (HMENU)107, nullptr, nullptr);

        HWND controls[] = {g_chat, g_input, g_send, g_attach, g_mode, g_connection, g_status};
        for (HWND control : controls) SendMessageW(control, WM_SETFONT, (WPARAM)g_font, TRUE);
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case 103:
            if (HIWORD(wp) == BN_CLICKED) SendMessageToChat();
            return 0;
        case 104:
            if (HIWORD(wp) == BN_CLICKED) AttachFile(hwnd);
            return 0;
        case 106:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int choice = (int)SendMessageW(g_connection, CB_GETCURSEL, 0, 0);
                const wchar_t* names[] = {L"Not connected", L"Studio selected", L"Game selected", L"Server selected"};
                SetWindowTextW(g_status, (std::wstring(names[choice]) + L" • demo only").c_str());
            }
            return 0;
        case 102:
            if (HIWORD(wp) == EN_VSCROLL) return 0;
            break;
        }
        break;
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wp;
        SetDarkEditColors(dc);
        static HBRUSH editBrush = CreateSolidBrush(PANEL);
        return (LRESULT)editBrush;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wp;
        SetTextColor(dc, MUTED);
        SetBkColor(dc, BG);
        static HBRUSH staticBrush = CreateSolidBrush(BG);
        return (LRESULT)staticBrush;
    }
    case WM_CTLCOLORLISTBOX: {
        HDC dc = (HDC)wp;
        SetTextColor(dc, TEXT);
        SetBkColor(dc, PANEL);
        static HBRUSH listBrush = CreateSolidBrush(PANEL);
        return (LRESULT)listBrush;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        HBRUSH bg = CreateSolidBrush(BG);
        FillRect(dc, &rc, bg);
        DeleteObject(bg);

        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, TEXT);
        HFONT old = (HFONT)SelectObject(dc, g_font);
        TextOutW(dc, 24, 14, L"PROMPTBOX", 9);
        SetTextColor(dc, MUTED);
        TextOutW(dc, 24, 62, L"CHAT", 4);

        HPEN pen = CreatePen(PS_SOLID, 1, RGB(48, 58, 78));
        HGDIOBJ oldPen = SelectObject(dc, pen);
        MoveToEx(dc, 24, 72, nullptr);
        LineTo(dc, 716, 72);
        SelectObject(dc, oldPen);
        DeleteObject(pen);

        SelectObject(dc, old);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        if (g_font) DeleteObject(g_font);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(BG);
    wc.lpszClassName = L"PromptBoxChatWindow";
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(WS_EX_TOPMOST, wc.lpszClassName, L"PromptBox",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 760, 570,
        nullptr, nullptr, instance, nullptr);

    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
