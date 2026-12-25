#ifndef WINUTILS_H
#define WINUTILS_H

#include <windows.h>

#include <string>

namespace winutils {

std::wstring utf8ToWide(const std::string& utf8);
std::string wideToUtf8(const std::wstring& wide);

std::wstring formatCurrency(double amount);
std::wstring formatNumber(double value, int decimals = 2);

int getDpi(HWND hwnd = nullptr);
int scaleDpi(int logicalPx, int dpi);

HFONT createUiFont(int pointSize, bool bold = false, int dpi = 0);
void applyFontToChildren(HWND parent, HFONT font);

std::string getWindowTextUtf8(HWND hwnd);
void setWindowTextUtf8(HWND hwnd, const std::string& text);

void centerWindow(HWND hwnd, HWND parent);
void fitSizeToWorkArea(int& width, int& height, HWND reference = nullptr);

} // namespace winutils

#endif // WINUTILS_H
