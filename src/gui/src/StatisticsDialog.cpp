#include "StatisticsDialog.h"

#include "WinUtils.h"

#include <commctrl.h>

#include <sstream>
#include <string>

namespace {

constexpr wchar_t kStatsDialogClass[] = L"StaffPayManagerStatisticsDialogClass";

void addListColumn(HWND listView, int index, const wchar_t* text, int width, int fmt = LVCFMT_LEFT) {
    LVCOLUMNW col{};
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
    col.pszText = const_cast<wchar_t*>(text);
    col.cx = width;
    col.fmt = fmt;
    ListView_InsertColumn(listView, index, &col);
}

void setListCell(HWND listView, int row, int col, const std::wstring& text) {
    LVITEMW item{};
    item.mask = LVIF_TEXT;
    item.iItem = row;
    item.iSubItem = col;
    item.pszText = const_cast<wchar_t*>(text.c_str());
    if (col == 0) {
        ListView_InsertItem(listView, &item);
    } else {
        ListView_SetItem(listView, &item);
    }
}

} // namespace

void StatisticsDialog::show(HWND parent, HINSTANCE hInstance, const SystemStatistics& stats) {
    StatisticsDialog dlg(parent, hInstance, stats);
    dlg.runModal();
}

StatisticsDialog::StatisticsDialog(HWND parent, HINSTANCE hInstance, const SystemStatistics& stats)
    : parent_(parent), hInstance_(hInstance), stats_(stats) {
    dpi_ = winutils::getDpi(parent);
    uiFont_ = winutils::createUiFont(9, false, dpi_);
    boldFont_ = winutils::createUiFont(10, true, dpi_);
}

StatisticsDialog::~StatisticsDialog() {
    if (uiFont_) DeleteObject(uiFont_);
    if (boldFont_) DeleteObject(boldFont_);
}

int StatisticsDialog::S(int px) const {
    return winutils::scaleDpi(px, dpi_);
}

void StatisticsDialog::runModal() {
    WNDCLASSW wc{};
    if (!GetClassInfoW(hInstance_, kStatsDialogClass, &wc)) {
        wc.lpfnWndProc = StatisticsDialog::WndProc;
        wc.hInstance = hInstance_;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.lpszClassName = kStatsDialogClass;
        RegisterClassW(&wc);
    }

    const DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME;
    const DWORD exStyle = WS_EX_DLGMODALFRAME;
    RECT rc{0, 0, S(720), S(510)};
    AdjustWindowRectEx(&rc, style, FALSE, exStyle);

    hwnd_ = CreateWindowExW(
        exStyle,
        kStatsDialogClass,
        L"员工与薪资统计分析看板",
        style,
        CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
        parent_, nullptr, hInstance_, this);

    if (!hwnd_) {
        return;
    }

    winutils::centerWindow(hwnd_, parent_);
    if (parent_) EnableWindow(parent_, FALSE);
    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);

    MSG msg{};
    while (!finished_ && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            finished_ = true;
            break;
        }
        if (!IsDialogMessageW(hwnd_, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (parent_) {
        EnableWindow(parent_, TRUE);
        SetForegroundWindow(parent_);
    }
    if (IsWindow(hwnd_)) {
        DestroyWindow(hwnd_);
    }
}

void StatisticsDialog::createControls(HWND hwnd) {
    CreateWindowW(L"BUTTON", L"总体概览", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                  S(16), S(12), S(688), S(96), hwnd, nullptr, hInstance_, nullptr);

    summaryLabel_ = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                  S(30), S(38), S(660), S(62), hwnd, nullptr, hInstance_, nullptr);

    CreateWindowW(L"STATIC", L"一、按岗位统计分布", WS_CHILD | WS_VISIBLE,
                  S(16), S(118), S(320), S(22), hwnd, nullptr, hInstance_, nullptr);

    roleList_ = CreateWindowExW(
        WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
        S(16), S(142), S(688), S(142), hwnd, nullptr, hInstance_, nullptr);
    ListView_SetExtendedListViewStyle(roleList_, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    addListColumn(roleList_, 0, L"岗位类型", S(136));
    addListColumn(roleList_, 1, L"人数", S(84), LVCFMT_RIGHT);
    addListColumn(roleList_, 2, L"占比", S(94), LVCFMT_RIGHT);
    addListColumn(roleList_, 3, L"月薪总额", S(180), LVCFMT_RIGHT);
    addListColumn(roleList_, 4, L"平均月薪", S(180), LVCFMT_RIGHT);

    CreateWindowW(L"STATIC", L"二、按部门薪资汇总（按月薪总额降序）", WS_CHILD | WS_VISIBLE,
                  S(16), S(296), S(380), S(22), hwnd, nullptr, hInstance_, nullptr);

    deptList_ = CreateWindowExW(
        WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
        S(16), S(320), S(688), S(134), hwnd, nullptr, hInstance_, nullptr);
    ListView_SetExtendedListViewStyle(deptList_, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    addListColumn(deptList_, 0, L"所属部门", S(196));
    addListColumn(deptList_, 1, L"人数", S(96), LVCFMT_RIGHT);
    addListColumn(deptList_, 2, L"月薪总额", S(190), LVCFMT_RIGHT);
    addListColumn(deptList_, 3, L"平均月薪", S(190), LVCFMT_RIGHT);

    CreateWindowW(L"BUTTON", L"关闭", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                  S(600), S(466), S(104), S(32), hwnd, reinterpret_cast<HMENU>(IDOK), hInstance_, nullptr);

    winutils::applyFontToChildren(hwnd, uiFont_);
}

void StatisticsDialog::populateData() {
    if (stats_.totalCount == 0) {
        SetWindowTextW(summaryLabel_, L"当前系统中暂无员工数据。请先添加员工或加载示例数据后再查看统计分析。");
        return;
    }

    const double malePct = 100.0 * stats_.maleCount / stats_.totalCount;
    const double femalePct = 100.0 * stats_.femaleCount / stats_.totalCount;

    std::wostringstream summary;
    summary << L"总人数：" << stats_.totalCount << L" 人    |    "
            << L"男性：" << stats_.maleCount << L" 人 (" << winutils::formatNumber(malePct, 1) << L"%)    |    "
            << L"女性：" << stats_.femaleCount << L" 人 (" << winutils::formatNumber(femalePct, 1) << L"%)\r\n"
            << L"月薪总额：" << winutils::formatCurrency(stats_.totalSalary) << L"    |    "
            << L"平均月薪：" << winutils::formatCurrency(stats_.averageSalary) << L"\r\n"
            << L"最高月薪：" << winutils::formatCurrency(stats_.maxSalary)
            << L" [" << winutils::utf8ToWide(stats_.maxSalaryEmployee) << L"]    |    "
            << L"最低月薪：" << winutils::formatCurrency(stats_.minSalary)
            << L" [" << winutils::utf8ToWide(stats_.minSalaryEmployee) << L"]";
    SetWindowTextW(summaryLabel_, summary.str().c_str());

    for (int i = 0; i < 4; ++i) {
        const auto& r = stats_.roleStats[i];
        const double pct = 100.0 * r.count / stats_.totalCount;
        setListCell(roleList_, i, 0, winutils::utf8ToWide(roleToDisplayName(r.role)));
        setListCell(roleList_, i, 1, std::to_wstring(r.count));
        setListCell(roleList_, i, 2, winutils::formatNumber(pct, 1) + L"%");
        setListCell(roleList_, i, 3, winutils::formatCurrency(r.totalSalary));
        setListCell(roleList_, i, 4, winutils::formatCurrency(r.averageSalary()));
    }

    int row = 0;
    for (const auto& d : stats_.departmentStats) {
        setListCell(deptList_, row, 0, winutils::utf8ToWide(d.department));
        setListCell(deptList_, row, 1, std::to_wstring(d.count));
        setListCell(deptList_, row, 2, winutils::formatCurrency(d.totalSalary));
        setListCell(deptList_, row, 3, winutils::formatCurrency(d.averageSalary()));
        ++row;
    }
}

LRESULT CALLBACK StatisticsDialog::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    StatisticsDialog* self = reinterpret_cast<StatisticsDialog*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<StatisticsDialog*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    if (!self) {
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    switch (msg) {
        case WM_CREATE:
            self->createControls(hwnd);
            self->populateData();
            return 0;

        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
                self->finished_ = true;
                return 0;
            }
            break;

        case WM_CLOSE:
            self->finished_ = true;
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
