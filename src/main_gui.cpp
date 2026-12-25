#include "MainWindow.h"

#include <commctrl.h>
#include <windows.h>

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    INITCOMMONCONTROLSEX icex{};
    icex.dwSize = sizeof(icex);
    icex.dwICC = ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    MainWindow window(hInstance);
    if (!window.create(nCmdShow)) {
        MessageBoxW(nullptr, L"主窗口初始化失败！", L"错误", MB_OK | MB_ICONERROR);
        return 1;
    }
    return window.runMessageLoop();
}
