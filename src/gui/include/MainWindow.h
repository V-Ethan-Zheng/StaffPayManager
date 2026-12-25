#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "EmployeeSystem.h"

#include <windows.h>

#include <string>
#include <vector>

class MainWindow {
public:
    explicit MainWindow(HINSTANCE hInstance);
    ~MainWindow();

    bool create(int nCmdShow);
    int runMessageLoop();

private:
    void createMenuBar(HWND hwnd);
    void createControls(HWND hwnd);
    void layoutControls(int width, int height);

    void refreshDepartmentFilter();
    void refreshTable();
    void updateColumnHeaders();
    void updateStatusBar(size_t displayedCount, double displayedSalarySum);

    int getSelectedEmployeeId() const;

    void onAddEmployee();
    void onEditEmployee();
    void onDeleteEmployee();
    void onRefreshSalesManagers();
    void onShowStatistics();
    void onOpenFile();
    bool onSaveFile(bool saveAs);
    void onLoadSampleData();
    void onResetFilters();
    void onColumnClick(int colIndex);

    bool hasAnySalesManager() const;

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    HINSTANCE hInstance_ = nullptr;
    HWND hwnd_ = nullptr;
    int dpi_ = 96;
    HFONT uiFont_ = nullptr;
    HFONT titleFont_ = nullptr;

    int S(int px) const;

    EmployeeSystem system_;
    std::string currentFilePath_;
    std::wstring statusHint_;
    bool dirty_ = false;

    SortField sortField_ = SortField::Id;
    bool sortAscending_ = true;
    std::vector<int> displayedIds_;

    // 顶部操作按钮
    HWND addBtn_ = nullptr;
    HWND editBtn_ = nullptr;
    HWND deleteBtn_ = nullptr;
    HWND statsBtn_ = nullptr;
    HWND openBtn_ = nullptr;
    HWND saveBtn_ = nullptr;
    HWND sampleBtn_ = nullptr;

    // 筛选栏控件
    HWND filterGroup_ = nullptr;
    HWND keywordLabel_ = nullptr;
    HWND keywordEdit_ = nullptr;
    HWND roleLabel_ = nullptr;
    HWND roleCombo_ = nullptr;
    HWND genderLabel_ = nullptr;
    HWND genderCombo_ = nullptr;
    HWND deptLabel_ = nullptr;
    HWND deptCombo_ = nullptr;
    HWND resetFilterBtn_ = nullptr;

    // 表格与状态栏
    HWND listView_ = nullptr;
    HWND statusBar_ = nullptr;
};

#endif // MAINWINDOW_H
