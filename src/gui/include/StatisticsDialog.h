#ifndef STATISTICSDIALOG_H
#define STATISTICSDIALOG_H

#include "EmployeeSystem.h"

#include <windows.h>

class StatisticsDialog {
public:
    static void show(HWND parent, HINSTANCE hInstance, const SystemStatistics& stats);

private:
    StatisticsDialog(HWND parent, HINSTANCE hInstance, const SystemStatistics& stats);
    ~StatisticsDialog();

    void runModal();
    void createControls(HWND hwnd);
    void populateData();

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    HWND parent_ = nullptr;
    HINSTANCE hInstance_ = nullptr;
    SystemStatistics stats_;

    HWND hwnd_ = nullptr;
    int dpi_ = 96;
    HFONT uiFont_ = nullptr;
    HFONT boldFont_ = nullptr;
    HWND summaryLabel_ = nullptr;
    HWND roleList_ = nullptr;
    HWND deptList_ = nullptr;
    bool finished_ = false;

    int S(int px) const;
};

#endif // STATISTICSDIALOG_H
