#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

#ifndef DWMWA_NCRENDERING_POLICY
#define DWMWA_NCRENDERING_POLICY 2
#endif
#ifndef DWMNCRP_DISABLED
#define DWMNCRP_DISABLED 2
#endif
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif
#ifndef DWMWA_COLOR_NONE
#define DWMWA_COLOR_NONE 0xFFFFFFFE
#endif


LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
static int GetResizeBorderThicknessForDpi(HWND hwnd);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"BlackOnTopWindowClass";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.style = CS_DBLCLKS;

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST,
        CLASS_NAME,
        L"Lanecover",
        WS_POPUP | WS_THICKFRAME,
        560, 50, 800, 100,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (!hwnd) return 0;

    {
        int policy = DWMNCRP_DISABLED;
        DwmSetWindowAttribute(hwnd, DWMWA_NCRENDERING_POLICY, &policy, sizeof(policy));
        DWORD none = DWMWA_COLOR_NONE;
        DwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR, &none, sizeof(none));
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_NCCALCSIZE: {
        if (wParam) {
            return 0;
        }
        break;
    }
    case WM_NCPAINT:
        return 0;
    case WM_NCACTIVATE:
        return 0;
    case WM_GETMINMAXINFO:
    {
        MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        HMONITOR hMon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi = { sizeof(mi) };
        if (GetMonitorInfo(hMon, &mi)) {
            RECT rcWork = mi.rcWork;
            RECT rcMon = mi.rcMonitor;
            mmi->ptMaxPosition.x = rcWork.left - rcMon.left;
            mmi->ptMaxPosition.y = rcWork.top - rcMon.top;
            mmi->ptMaxSize.x = rcWork.right - rcWork.left;
            mmi->ptMaxSize.y = rcWork.bottom - rcWork.top;
        }
        return 0;
    }
    case WM_NCHITTEST:
    {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        RECT wr; GetWindowRect(hwnd, &wr);
        int x = pt.x - wr.left;
        int y = pt.y - wr.top;
        int w = wr.right - wr.left;
        int h = wr.bottom - wr.top;

        const int border = GetResizeBorderThicknessForDpi(hwnd);

        bool left = x < border;
        bool right = x >= w - border;
        bool top = y < border;
        bool bottom = y >= h - border;

        if (top && left)    return HTTOPLEFT;
        if (top && right)   return HTTOPRIGHT;
        if (bottom && left) return HTBOTTOMLEFT;
        if (bottom && right)return HTBOTTOMRIGHT;
        if (left)           return HTLEFT;
        if (right)          return HTRIGHT;
        if (top)            return HTTOP;
        if (bottom)         return HTBOTTOM;

        return HTCAPTION;
    }
    case WM_NCRBUTTONDOWN:
    case WM_RBUTTONDOWN:
        ShowWindow(hwnd, SW_MINIMIZE);
        return 0;
    case WM_NCLBUTTONDBLCLK:
    case WM_LBUTTONDBLCLK:
        DestroyWindow(hwnd);
        return 0;
    case WM_ERASEBKGND:
        // HDC hdc = (HDC)wParam; RECT rc; GetClientRect(hwnd, &rc);
        // FillRect(hdc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

static int GetResizeBorderThicknessForDpi(HWND hwnd)
{
    UINT dpi = 96;
    HMODULE user = GetModuleHandleW(L"user32.dll");
    auto pGetDpiForWindow = reinterpret_cast<UINT(WINAPI*)(HWND)>(
        GetProcAddress(user, "GetDpiForWindow"));
    auto pGetSystemMetricsForDpi = reinterpret_cast<int (WINAPI*)(int, UINT)>(
        GetProcAddress(user, "GetSystemMetricsForDpi"));

    if (pGetDpiForWindow) dpi = pGetDpiForWindow(hwnd);

    int cxFrame, cyFrame, pad;
    if (pGetSystemMetricsForDpi) {
        cxFrame = pGetSystemMetricsForDpi(SM_CXFRAME, dpi);
        cyFrame = pGetSystemMetricsForDpi(SM_CYFRAME, dpi);
        pad = pGetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
    }
    else {
        cxFrame = GetSystemMetrics(SM_CXFRAME);
        cyFrame = GetSystemMetrics(SM_CYFRAME);
        pad = GetSystemMetrics(SM_CXPADDEDBORDER);
    }

    int thickness = max(cxFrame, cyFrame) + pad;
    return max(thickness, 1);
}