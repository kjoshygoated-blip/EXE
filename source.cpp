
#define UNICODE
#define _UNICODE

#include <windows.h>
#include <gdiplus.h>
#include <commdlg.h>
#include <string>
#include <algorithm>

using namespace Gdiplus;
using namespace std;

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comdlg32.lib")

const int WIN_W = 820;
const int WIN_H = 286;

wstring prompt;
wstring attachedFile;
wstring submitted;

wstring modes[] = {L"Auto", L"Fast", L"Quality"};
wstring targets[] = {L"Studio", L"Game", L"Server"};

int modeIndex = 0;
int targetIndex = 0;
int openMenu = 0;

HWND hwnd;
ULONG_PTR gdiplusToken;

Color C(BYTE r, BYTE g, BYTE b) {
    return Color(255, r, g, b);
}

void RoundRect(Graphics& g, float x, float y,
               float w, float h, float radius,
               Color color, bool outline = false) {
    GraphicsPath path;

    path.AddArc(x,y,radius,radius,180,90);
    path.AddArc(x+w-radius,y,radius,radius,270,90);
    path.AddArc(x+w-radius,y+h-radius,radius,radius,0,90);
    path.AddArc(x,y+h-radius,radius,radius,90,90);
    path.CloseFigure();

    SolidBrush brush(color);
    Pen pen(C(229,230,241),1);

    if (outline) g.DrawPath(&pen,&path);
    else g.FillPath(&brush,&path);
}

void DrawText(Graphics& g, wstring text,
              float x,float y,float size,
              Color color,bool bold=false) {
    FontFamily family(L"Segoe UI");
    Font font(&family,size,
        bold ? FontStyleBold : FontStyleRegular,
        UnitPixel);
    SolidBrush brush(color);
    g.DrawString(text.c_str(),-1,&font,
        PointF(x,y),&brush);
}

void DrawButton(Graphics& g,int id,float x,float y,
                float w,const wstring& text,
                bool primary=false) {
    RoundRect(g,x,y,w,36,10,
        primary ? C(91,91,220) : C(246,246,251));

    DrawText(g,text,x+12,y+10,12,
        primary ? C(255,255,255) : C(75,77,105),true);
}

void ChooseFile() {
    wchar_t file[MAX_PATH] = {};

    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"All Files\0*.*\0";
    ofn.Flags = OFN_FILEMUSTEXIST;

    if (GetOpenFileNameW(&ofn)) {
        attachedFile = file;
        size_t pos = attachedFile.find_last_of(L"\\/");
        if (pos != wstring::npos)
            attachedFile = attachedFile.substr(pos+1);
    }
}

void DrawInterface(HDC hdc) {
    Graphics g(hdc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    g.Clear(C(0,0,0,0));

    RoundRect(g,2,2,WIN_W-4,WIN_H-4,22,C(255,255,255));
    RoundRect(g,2,2,WIN_W-4,62,22,C(246,246,253));

    SolidBrush white(C(255,255,255));
    g.FillRectangle(&white,3,42,WIN_W-6,20);

    DrawText(g,L"PromptBox",24,17,20,C(49,51,83),true);
    DrawText(g,L"Your creative workspace",145,22,12,C(139,141,163));

    DrawText(g,L"—",WIN_W-74,18,17,C(132,134,154),true);
    DrawText(g,L"×",WIN_W-39,16,20,C(132,134,154),true);

    DrawText(g,L"What would you like to create?",25,78,15,C(66,68,96),true);

    RoundRect(g,22,105,WIN_W-44,76,14,C(250,250,253));
    RoundRect(g,22,105,WIN_W-44,76,14,C(229,230,241),true);

    wstring shown = prompt.empty()
        ? L"Make me something amazing..."
        : prompt;

    DrawText(g,shown,40,127,16,
        prompt.empty() ? C(164,166,184) : C(52,54,77));

    if (!attachedFile.empty()) {
        RoundRect(g,34,153,260,22,8,C(237,238,250));
        DrawText(g,attachedFile,44,156,11,C(83,85,135));
    }

    DrawButton(g,1,22,197,112,L"+  Attach");
    DrawButton(g,2,145,197,142,L"Mode: "+modes[modeIndex]+L"  v");
    DrawButton(g,3,298,197,148,L"Type: "+targets[targetIndex]+L"  v");
    DrawButton(g,4,WIN_W-166,197,144,L"Create  >",true);

    DrawText(g,L"Ctrl + Shift + H  hide/show     Ctrl + Shift + Q  quit",
        25,253,10,C(164,166,183));
}

void CreatePrompt() {
    if (prompt.empty()) {
        MessageBoxW(hwnd,L"Enter a prompt first!",
            L"PromptBox",MB_OK|MB_ICONINFORMATION);
        return;
    }

    submitted = prompt;
    prompt.clear();

    InvalidateRect(hwnd,nullptr,TRUE);

    MessageBoxW(hwnd,
        L"Your prompt was submitted successfully!\n\nAI generation will be connected in a future update.",
        L"PromptBox",MB_OK|MB_ICONINFORMATION);
}

LRESULT CALLBACK WindowProc(HWND window,UINT msg,
                            WPARAM wp,LPARAM lp) {
    switch(msg) {

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(window,&ps);
        DrawInterface(hdc);
        EndPaint(window,&ps);
        return 0;
    }

    case WM_CHAR:
        if (wp == VK_BACK) {
            if (!prompt.empty()) prompt.pop_back();
        }
        else if (wp >= 32 && wp < 127) {
            prompt += (wchar_t)wp;
        }

        InvalidateRect(window,nullptr,TRUE);
        return 0;

    case WM_LBUTTONDOWN: {
        int x = LOWORD(lp);
        int y = HIWORD(lp);

        if (x > WIN_W-55 && y < 55) {
            DestroyWindow(window);
            return 0;
        }

        if (x > WIN_W-90 && x < WIN_W-50 && y < 55) {
            ShowWindow(window,SW_MINIMIZE);
            return 0;
        }

        if (y >= 197 && y <= 235) {
            if (x >= 22 && x <= 134) {
                ChooseFile();
            }
            else if (x >= 145 && x <= 287) {
                modeIndex = (modeIndex+1)%3;
            }
            else if (x >= 298 && x <= 446) {
                targetIndex = (targetIndex+1)%3;
            }
            else if (x >= WIN_W-166 && x <= WIN_W-22) {
                CreatePrompt();
            }

            InvalidateRect(window,nullptr,TRUE);
            return 0;
        }

        if (y >= 105 && y <= 181) {
            SetFocus(window);
            return 0;
        }

        return 0;
    }

    case WM_KEYDOWN:
        if (wp == VK_RETURN) {
            CreatePrompt();
            return 0;
        }

        if (wp == VK_ESCAPE) {
            DestroyWindow(window);
            return 0;
        }
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(window,msg,wp,lp);
}

int WINAPI WinMain(HINSTANCE instance,
                   HINSTANCE,
                   LPSTR,
                   int) {

    GdiplusStartupInput gdiplusStartupInput;

    if (GdiplusStartup(&gdiplusToken,
        &gdiplusStartupInput,nullptr) != Ok) {
        return 1;
    }

    const wchar_t CLASS_NAME[] = L"PromptBoxWindow";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr,IDC_ARROW);
    wc.hbrBackground = nullptr;

    RegisterClassW(&wc);

    hwnd = CreateWindowExW(
        WS_EX_LAYERED,
        CLASS_NAME,
        L"PromptBox",
        WS_POPUP | WS_VISIBLE,
        (GetSystemMetrics(SM_CXSCREEN)-WIN_W)/2,
        (GetSystemMetrics(SM_CYSCREEN)-WIN_H)/2,
        WIN_W,
        WIN_H,
        nullptr,
        nullptr,
        instance,
        nullptr
    );

    if (!hwnd) {
        GdiplusShutdown(gdiplusToken);
        return 1;
    }

    SetLayeredWindowAttributes(hwnd,0,255,LWA_ALPHA);

    ShowWindow(hwnd,SW_SHOW);
    UpdateWindow(hwnd);
    SetFocus(hwnd);

    MSG msg;

    while (GetMessageW(&msg,nullptr,0,0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    GdiplusShutdown(gdiplusToken);
    return 0;
}
