#include "WinUtils.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace winutils {

std::wstring utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) {
        return L"";
    }
    int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (sizeNeeded <= 0) {
        return L"";
    }
    std::wstring result(static_cast<size_t>(sizeNeeded), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), result.data(), sizeNeeded);
    return result;
}

std::string wideToUtf8(const std::wstring& wide) {
    if (wide.empty()) {
        return "";
    }
    int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()),
                                         nullptr, 0, nullptr, nullptr);
    if (sizeNeeded <= 0) {
        return "";
    }
    std::string result(static_cast<size_t>(sizeNeeded), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()),
                        result.data(), sizeNeeded, nullptr, nullptr);
    return result;
}

std::wstring formatCurrency(double amount) {
    std::wostringstream oss;
    oss << L"¥" << std::fixed << std::setprecision(2) << amount;
    return oss.str();
}

std::wstring formatNumber(double value, int decimals) {
    std::wostringstream oss;
    oss << std::fixed << std::setprecision(decimals) << value;
    return oss.str();
}

int getDpi(HWND hwnd) {
    using GetDpiForWindowFn = UINT(WINAPI*)(HWND);
    static auto pGetDpiForWindow = reinterpret_cast<GetDpiForWindowFn>(
        reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow")));
    if (hwnd && pGetDpiForWindow) {
        UINT dpi = pGetDpiForWindow(hwnd);
        if (dpi >= 96) {
            return static_cast<int>(dpi);
        }
    }
    HDC hdc = GetDC(hwnd);
    int dpi = hdc ? GetDeviceCaps(hdc, LOGPIXELSY) : 96;
    if (hdc) {
        ReleaseDC(hwnd, hdc);
    }
    return dpi >= 96 ? dpi : 96;
}

int scaleDpi(int logicalPx, int dpi) {
    return MulDiv(logicalPx, dpi, 96);
}

HFONT createUiFont(int pointSize, bool bold, int dpi) {
    int effectiveDpi = dpi >= 96 ? dpi : getDpi(nullptr);
    int height = -MulDiv(pointSize, effectiveDpi, 72);
    return CreateFontW(
        height, 0, 0, 0,
        bold ? FW_SEMIBOLD : FW_NORMAL,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        L"Microsoft YaHei UI"
    );
}

void applyFontToChildren(HWND parent, HFONT font) {
    EnumChildWindows(
        parent,
        [](HWND child, LPARAM lParam) -> BOOL {
            SendMessageW(child, WM_SETFONT, static_cast<WPARAM>(lParam), TRUE);
            return TRUE;
        },
        reinterpret_cast<LPARAM>(font));
}

std::string getWindowTextUtf8(HWND hwnd) {
    int len = GetWindowTextLengthW(hwnd);
    if (len <= 0) {
        return "";
    }
    std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(hwnd, buf.data(), len + 1);
    buf.resize(static_cast<size_t>(len));
    return wideToUtf8(buf);
}

void setWindowTextUtf8(HWND hwnd, const std::string& text) {
    SetWindowTextW(hwnd, utf8ToWide(text).c_str());
}

void centerWindow(HWND hwnd, HWND parent) {
    RECT rcWin{};
    GetWindowRect(hwnd, &rcWin);
    int w = rcWin.right - rcWin.left;
    int h = rcWin.bottom - rcWin.top;

    RECT rcWork{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &rcWork, 0);

    RECT rcParent = rcWork;
    if (parent && IsWindow(parent)) {
        GetWindowRect(parent, &rcParent);
    }

    int x = rcParent.left + ((rcParent.right - rcParent.left) - w) / 2;
    int y = rcParent.top + ((rcParent.bottom - rcParent.top) - h) / 2;
    x = std::max(static_cast<int>(rcWork.left), std::min(x, static_cast<int>(rcWork.right) - w));
    y = std::max(static_cast<int>(rcWork.top), std::min(y, static_cast<int>(rcWork.bottom) - h));
    SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

void fitSizeToWorkArea(int& width, int& height, HWND reference) {
    RECT rcWork{};
    HMONITOR mon = reference ? MonitorFromWindow(reference, MONITOR_DEFAULTTONEAREST)
                             : MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (mon && GetMonitorInfoW(mon, &mi)) {
        rcWork = mi.rcWork;
    } else {
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &rcWork, 0);
    }
    int maxW = static_cast<int>((rcWork.right - rcWork.left) * 0.94);
    int maxH = static_cast<int>((rcWork.bottom - rcWork.top) * 0.92);
    if (width > maxW) width = maxW;
    if (height > maxH) height = maxH;
}

} // namespace winutils
