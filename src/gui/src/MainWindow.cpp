#include "MainWindow.h"

#include "EmployeeDialog.h"
#include "StatisticsDialog.h"
#include "WinUtils.h"

#include <commctrl.h>
#include <commdlg.h>

#include <sstream>

namespace {

constexpr wchar_t kMainWindowClass[] = L"StaffPayManagerMainWindow";

enum CommandId {
    IDM_FILE_OPEN = 1001,
    IDM_FILE_SAVE,
    IDM_FILE_SAVE_AS,
    IDM_FILE_SAMPLE,
    IDM_FILE_EXIT,

    IDM_EMP_ADD = 1101,
    IDM_EMP_EDIT,
    IDM_EMP_DELETE,
    IDM_EMP_REFRESH_SALES_MGR,
    IDM_VIEW_STATS,

    IDC_KEYWORD_EDIT = 1201,
    IDC_ROLE_FILTER,
    IDC_GENDER_FILTER,
    IDC_DEPT_FILTER,
    IDC_RESET_FILTER_BTN,
    IDC_EMPLOYEE_LIST,
    IDC_STATUS_BAR
};

struct ColumnSpec {
    const wchar_t* title;
    int width;
    int fmt;
    int sortFieldIndex; // -1 表示不可排序
};

constexpr ColumnSpec kColumns[] = {
    {L"编号",         84,  LVCFMT_RIGHT,  static_cast<int>(SortField::Id)},
    {L"姓名",         102, LVCFMT_LEFT,   static_cast<int>(SortField::Name)},
    {L"性别",         64,  LVCFMT_CENTER, static_cast<int>(SortField::Gender)},
    {L"岗位类型",     104, LVCFMT_LEFT,   static_cast<int>(SortField::Role)},
    {L"所属部门",     128, LVCFMT_LEFT,   static_cast<int>(SortField::Department)},
    {L"职级/级别",    134, LVCFMT_LEFT,   static_cast<int>(SortField::Level)},
    {L"薪资构成明细", 370, LVCFMT_LEFT,   -1},
    {L"实发月薪",     132, LVCFMT_RIGHT,  static_cast<int>(SortField::Salary)},
};

constexpr int kColCount = static_cast<int>(sizeof(kColumns) / sizeof(kColumns[0]));
constexpr int kDetailColIndex = 6;

} // namespace

MainWindow::MainWindow(HINSTANCE hInstance) : hInstance_(hInstance) {
    dpi_ = winutils::getDpi(nullptr);
    uiFont_ = winutils::createUiFont(9, false, dpi_);
    titleFont_ = winutils::createUiFont(10, true, dpi_);
}

MainWindow::~MainWindow() {
    if (uiFont_) DeleteObject(uiFont_);
    if (titleFont_) DeleteObject(titleFont_);
}

int MainWindow::S(int px) const {
    return winutils::scaleDpi(px, dpi_);
}

bool MainWindow::create(int nCmdShow) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MainWindow::WndProc;
    wc.hInstance = hInstance_;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.lpszClassName = kMainWindowClass;

    if (!RegisterClassExW(&wc)) {
        return false;
    }

    int initW = S(1180);
    int initH = S(700);
    winutils::fitSizeToWorkArea(initW, initH, nullptr);

    hwnd_ = CreateWindowExW(
        0,
        kMainWindowClass,
        L"公司员工信息管理系统 - StaffPayManager v2.0",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, initW, initH,
        nullptr, nullptr, hInstance_, this);

    if (!hwnd_) {
        return false;
    }

    winutils::centerWindow(hwnd_, nullptr);
    ShowWindow(hwnd_, nCmdShow);
    UpdateWindow(hwnd_);
    return true;
}

int MainWindow::runMessageLoop() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

void MainWindow::createMenuBar(HWND hwnd) {
    HMENU menuBar = CreateMenu();

    HMENU fileMenu = CreatePopupMenu();
    AppendMenuW(fileMenu, MF_STRING, IDM_FILE_OPEN, L"打开数据文件(&O)...");
    AppendMenuW(fileMenu, MF_STRING, IDM_FILE_SAVE, L"保存(&S)");
    AppendMenuW(fileMenu, MF_STRING, IDM_FILE_SAVE_AS, L"另存为(&A)...");
    AppendMenuW(fileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fileMenu, MF_STRING, IDM_FILE_SAMPLE, L"加载示例数据(&D)");
    AppendMenuW(fileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fileMenu, MF_STRING, IDM_FILE_EXIT, L"退出(&X)");
    AppendMenuW(menuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(fileMenu), L"文件(&F)");

    HMENU empMenu = CreatePopupMenu();
    AppendMenuW(empMenu, MF_STRING, IDM_EMP_ADD, L"添加员工(&N)...");
    AppendMenuW(empMenu, MF_STRING, IDM_EMP_EDIT, L"编辑选中员工(&E)...");
    AppendMenuW(empMenu, MF_STRING, IDM_EMP_DELETE, L"删除选中员工(&D)");
    AppendMenuW(empMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(empMenu, MF_STRING, IDM_EMP_REFRESH_SALES_MGR, L"同步所有销售经理部门业绩(&R)");
    AppendMenuW(menuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(empMenu), L"员工管理(&E)");

    HMENU statsMenu = CreatePopupMenu();
    AppendMenuW(statsMenu, MF_STRING, IDM_VIEW_STATS, L"打开统计分析看板(&T)...");
    AppendMenuW(menuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(statsMenu), L"统计分析(&S)");

    SetMenu(hwnd, menuBar);
}

void MainWindow::createControls(HWND hwnd) {
    dpi_ = winutils::getDpi(hwnd);
    if (uiFont_) DeleteObject(uiFont_);
    if (titleFont_) DeleteObject(titleFont_);
    uiFont_ = winutils::createUiFont(9, false, dpi_);
    titleFont_ = winutils::createUiFont(10, true, dpi_);

    // 顶部操作按钮栏
    addBtn_ = CreateWindowW(L"BUTTON", L"+ 添加员工", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                            S(14), S(12), S(112), S(32), hwnd, reinterpret_cast<HMENU>(IDM_EMP_ADD), hInstance_, nullptr);
    editBtn_ = CreateWindowW(L"BUTTON", L"编辑选中", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                             S(134), S(12), S(96), S(32), hwnd, reinterpret_cast<HMENU>(IDM_EMP_EDIT), hInstance_, nullptr);
    deleteBtn_ = CreateWindowW(L"BUTTON", L"删除选中", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                               S(238), S(12), S(96), S(32), hwnd, reinterpret_cast<HMENU>(IDM_EMP_DELETE), hInstance_, nullptr);
    statsBtn_ = CreateWindowW(L"BUTTON", L"统计分析看板", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                              S(350), S(12), S(124), S(32), hwnd, reinterpret_cast<HMENU>(IDM_VIEW_STATS), hInstance_, nullptr);
    openBtn_ = CreateWindowW(L"BUTTON", L"打开文件", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                             S(490), S(12), S(92), S(32), hwnd, reinterpret_cast<HMENU>(IDM_FILE_OPEN), hInstance_, nullptr);
    saveBtn_ = CreateWindowW(L"BUTTON", L"保存文件", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                             S(590), S(12), S(92), S(32), hwnd, reinterpret_cast<HMENU>(IDM_FILE_SAVE), hInstance_, nullptr);
    sampleBtn_ = CreateWindowW(L"BUTTON", L"加载示例数据", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                               S(698), S(12), S(120), S(32), hwnd, reinterpret_cast<HMENU>(IDM_FILE_SAMPLE), hInstance_, nullptr);

    // 搜索与多维筛选分组栏
    filterGroup_ = CreateWindowW(L"BUTTON", L"实时搜索与多维筛选（点击表头可升降序排序，双击行可编辑）",
                                 WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                                 S(14), S(54), S(1120), S(72), hwnd, nullptr, hInstance_, nullptr);

    keywordLabel_ = CreateWindowW(L"STATIC", L"关键词:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                                  S(28), S(84), S(56), S(26), hwnd, nullptr, hInstance_, nullptr);
    keywordEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                   S(86), S(84), S(200), S(26), hwnd, reinterpret_cast<HMENU>(IDC_KEYWORD_EDIT), hInstance_, nullptr);
    SendMessageW(keywordEdit_, EM_SETCUEBANNER, FALSE, reinterpret_cast<LPARAM>(L"编号 / 姓名 / 部门 / 级别"));

    roleLabel_ = CreateWindowW(L"STATIC", L"岗位:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                               S(302), S(84), S(42), S(26), hwnd, nullptr, hInstance_, nullptr);
    roleCombo_ = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                               S(346), S(84), S(118), S(200), hwnd, reinterpret_cast<HMENU>(IDC_ROLE_FILTER), hInstance_, nullptr);
    SendMessageW(roleCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"全部岗位"));
    SendMessageW(roleCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"经理"));
    SendMessageW(roleCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"技术人员"));
    SendMessageW(roleCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"销售人员"));
    SendMessageW(roleCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"销售经理"));
    SendMessageW(roleCombo_, CB_SETCURSEL, 0, 0);

    genderLabel_ = CreateWindowW(L"STATIC", L"性别:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                                 S(480), S(84), S(42), S(26), hwnd, nullptr, hInstance_, nullptr);
    genderCombo_ = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                                 S(524), S(84), S(84), S(160), hwnd, reinterpret_cast<HMENU>(IDC_GENDER_FILTER), hInstance_, nullptr);
    SendMessageW(genderCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"全部"));
    SendMessageW(genderCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"男"));
    SendMessageW(genderCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"女"));
    SendMessageW(genderCombo_, CB_SETCURSEL, 0, 0);

    deptLabel_ = CreateWindowW(L"STATIC", L"部门:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                               S(624), S(84), S(42), S(26), hwnd, nullptr, hInstance_, nullptr);
    deptCombo_ = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                               S(668), S(84), S(148), S(220), hwnd, reinterpret_cast<HMENU>(IDC_DEPT_FILTER), hInstance_, nullptr);
    SendMessageW(deptCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"全部部门"));
    SendMessageW(deptCombo_, CB_SETCURSEL, 0, 0);

    resetFilterBtn_ = CreateWindowW(L"BUTTON", L"重置筛选", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                    S(832), S(83), S(94), S(28), hwnd, reinterpret_cast<HMENU>(IDC_RESET_FILTER_BTN), hInstance_, nullptr);

    // 员工数据表格
    listView_ = CreateWindowExW(
        WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        S(14), S(136), S(1120), S(460), hwnd, reinterpret_cast<HMENU>(IDC_EMPLOYEE_LIST), hInstance_, nullptr);
    ListView_SetExtendedListViewStyle(
        listView_, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

    for (int i = 0; i < kColCount; ++i) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
        col.pszText = const_cast<wchar_t*>(kColumns[i].title);
        col.cx = S(kColumns[i].width);
        col.fmt = kColumns[i].fmt;
        ListView_InsertColumn(listView_, i, &col);
    }

    // 底部状态栏
    statusBar_ = CreateWindowExW(
        0, STATUSCLASSNAMEW, nullptr,
        WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
        0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(IDC_STATUS_BAR), hInstance_, nullptr);

    winutils::applyFontToChildren(hwnd, uiFont_);
    updateColumnHeaders();
}

void MainWindow::layoutControls(int width, int height) {
    if (!listView_ || !statusBar_) {
        return;
    }
    SendMessageW(statusBar_, WM_SIZE, 0, 0);
    RECT rcStatus{};
    GetWindowRect(statusBar_, &rcStatus);
    int statusHeight = rcStatus.bottom - rcStatus.top;

    int margin = S(14);
    int contentWidth = (width > 2 * margin + S(200)) ? (width - 2 * margin) : S(200);
    MoveWindow(filterGroup_, margin, S(54), contentWidth, S(72), TRUE);

    int listTop = S(136);
    int listHeight = height - listTop - statusHeight - S(10);
    if (listHeight < S(120)) listHeight = S(120);
    MoveWindow(listView_, margin, listTop, contentWidth, listHeight, TRUE);

    // 窗口变宽时自动将多余宽度分配给“薪资构成明细”列
    int otherColsWidth = 0;
    for (int i = 0; i < kColCount; ++i) {
        if (i != kDetailColIndex) {
            otherColsWidth += ListView_GetColumnWidth(listView_, i);
        }
    }
    int scrollbarPad = GetSystemMetrics(SM_CXVSCROLL) + S(8);
    int availableForDetail = contentWidth - otherColsWidth - scrollbarPad;
    int minDetailWidth = S(kColumns[kDetailColIndex].width);
    ListView_SetColumnWidth(listView_, kDetailColIndex,
                            availableForDetail > minDetailWidth ? availableForDetail : minDetailWidth);
}

void MainWindow::refreshDepartmentFilter() {
    std::string previousSelection;
    int curSel = static_cast<int>(SendMessageW(deptCombo_, CB_GETCURSEL, 0, 0));
    if (curSel > 0) {
        int len = static_cast<int>(SendMessageW(deptCombo_, CB_GETLBTEXTLEN, curSel, 0));
        if (len > 0) {
            std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
            SendMessageW(deptCombo_, CB_GETLBTEXT, curSel, reinterpret_cast<LPARAM>(buf.data()));
            buf.resize(static_cast<size_t>(len));
            previousSelection = winutils::wideToUtf8(buf);
        }
    }

    SendMessageW(deptCombo_, CB_RESETCONTENT, 0, 0);
    SendMessageW(deptCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"全部部门"));

    auto depts = system_.getUniqueDepartments();
    int restoreIdx = 0;
    for (size_t i = 0; i < depts.size(); ++i) {
        std::wstring wDept = winutils::utf8ToWide(depts[i]);
        SendMessageW(deptCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(wDept.c_str()));
        if (depts[i] == previousSelection) {
            restoreIdx = static_cast<int>(i) + 1;
        }
    }
    SendMessageW(deptCombo_, CB_SETCURSEL, restoreIdx, 0);
}

void MainWindow::refreshTable() {
    EmployeeFilter filter;
    filter.keyword = winutils::getWindowTextUtf8(keywordEdit_);

    int roleSel = static_cast<int>(SendMessageW(roleCombo_, CB_GETCURSEL, 0, 0));
    if (roleSel >= 1 && roleSel <= 4) {
        filter.role = static_cast<EmployeeRole>(roleSel - 1);
    }

    int genderSel = static_cast<int>(SendMessageW(genderCombo_, CB_GETCURSEL, 0, 0));
    if (genderSel == 1) filter.gender = 'M';
    else if (genderSel == 2) filter.gender = 'F';

    int deptSel = static_cast<int>(SendMessageW(deptCombo_, CB_GETCURSEL, 0, 0));
    if (deptSel > 0) {
        int len = static_cast<int>(SendMessageW(deptCombo_, CB_GETLBTEXTLEN, deptSel, 0));
        if (len > 0) {
            std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
            SendMessageW(deptCombo_, CB_GETLBTEXT, deptSel, reinterpret_cast<LPARAM>(buf.data()));
            buf.resize(static_cast<size_t>(len));
            filter.department = winutils::wideToUtf8(buf);
        }
    }

    auto rows = system_.queryEmployees(filter, sortField_, sortAscending_);
    SendMessageW(listView_, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(listView_);
    displayedIds_.clear();
    displayedIds_.reserve(rows.size());

    double salarySum = 0.0;
    for (size_t i = 0; i < rows.size(); ++i) {
        const Employee* e = rows[i];
        displayedIds_.push_back(e->getId());
        const double salary = e->calculateSalary();
        salarySum += salary;

        std::wstring idText = std::to_wstring(e->getId());
        std::wstring nameText = winutils::utf8ToWide(e->getName());
        std::wstring genderText = (e->getGender() == 'M') ? L"男" : L"女";
        std::wstring roleText = winutils::utf8ToWide(e->getRoleName());
        std::wstring deptText = winutils::utf8ToWide(e->getDepartment());
        std::wstring levelText = winutils::utf8ToWide(e->getLevel());
        std::wstring detailText = winutils::utf8ToWide(e->getSalaryDetail());
        std::wstring salaryText = winutils::formatCurrency(salary);

        LVITEMW item{};
        item.mask = LVIF_TEXT;
        item.iItem = static_cast<int>(i);
        item.iSubItem = 0;
        item.pszText = const_cast<wchar_t*>(idText.c_str());
        ListView_InsertItem(listView_, &item);

        ListView_SetItemText(listView_, static_cast<int>(i), 1, const_cast<wchar_t*>(nameText.c_str()));
        ListView_SetItemText(listView_, static_cast<int>(i), 2, const_cast<wchar_t*>(genderText.c_str()));
        ListView_SetItemText(listView_, static_cast<int>(i), 3, const_cast<wchar_t*>(roleText.c_str()));
        ListView_SetItemText(listView_, static_cast<int>(i), 4, const_cast<wchar_t*>(deptText.c_str()));
        ListView_SetItemText(listView_, static_cast<int>(i), 5, const_cast<wchar_t*>(levelText.c_str()));
        ListView_SetItemText(listView_, static_cast<int>(i), 6, const_cast<wchar_t*>(detailText.c_str()));
        ListView_SetItemText(listView_, static_cast<int>(i), 7, const_cast<wchar_t*>(salaryText.c_str()));
    }

    SendMessageW(listView_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(listView_, nullptr, TRUE);
    updateStatusBar(rows.size(), salarySum);
}

void MainWindow::updateColumnHeaders() {
    for (int i = 0; i < kColCount; ++i) {
        std::wstring title = kColumns[i].title;
        if (kColumns[i].sortFieldIndex == static_cast<int>(sortField_)) {
            title += sortAscending_ ? L" ▲" : L" ▼";
        }
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT;
        col.pszText = const_cast<wchar_t*>(title.c_str());
        ListView_SetColumn(listView_, i, &col);
    }
}

void MainWindow::updateStatusBar(size_t displayedCount, double displayedSalarySum) {
    const size_t totalCount = system_.getAllEmployees().size();
    std::wostringstream oss;
    oss << L"当前显示 " << displayedCount << L" / 共 " << totalCount << L" 名员工"
        << L"    |    当前列表月薪合计：" << winutils::formatCurrency(displayedSalarySum)
        << L"    |    数据文件："
        << (currentFilePath_.empty() ? L"未保存（内存）" : winutils::utf8ToWide(currentFilePath_))
        << (dirty_ ? L" *" : L"");
    if (!statusHint_.empty()) {
        oss << L"    |    " << statusHint_;
    }
    SendMessageW(statusBar_, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(oss.str().c_str()));
}

bool MainWindow::hasAnySalesManager() const {
    for (const Employee* e : system_.getAllEmployees()) {
        if (e->getRoleType() == EmployeeRole::SalesManager) {
            return true;
        }
    }
    return false;
}

int MainWindow::getSelectedEmployeeId() const {
    int sel = ListView_GetNextItem(listView_, -1, LVNI_SELECTED);
    if (sel < 0 || static_cast<size_t>(sel) >= displayedIds_.size()) {
        return -1;
    }
    return displayedIds_[static_cast<size_t>(sel)];
}

void MainWindow::onAddEmployee() {
    auto emp = EmployeeDialog::showAdd(hwnd_, hInstance_, system_);
    if (!emp) {
        return;
    }
    const bool isSalesman = (emp->getRoleType() == EmployeeRole::Salesman);
    std::string err;
    if (!system_.addEmployee(std::move(emp), &err)) {
        MessageBoxW(hwnd_, winutils::utf8ToWide(err).c_str(), L"添加失败", MB_OK | MB_ICONERROR);
        return;
    }
    dirty_ = true;
    if (isSalesman && hasAnySalesManager()) {
        statusHint_ = L"提示：销售员变动后可通过“员工管理 -> 同步所有销售经理部门业绩”更新业绩";
    } else {
        statusHint_.clear();
    }
    refreshDepartmentFilter();
    refreshTable();
}

void MainWindow::onEditEmployee() {
    int id = getSelectedEmployeeId();
    if (id < 0) {
        MessageBoxW(hwnd_, L"请先在表格中选中要编辑的员工行。", L"提示", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const Employee* existing = system_.searchEmployee(id);
    if (!existing) {
        return;
    }
    const bool wasSalesman = (existing->getRoleType() == EmployeeRole::Salesman);
    auto updated = EmployeeDialog::showEdit(hwnd_, hInstance_, system_, *existing);
    if (!updated) {
        return;
    }
    const bool isSalesman = (updated->getRoleType() == EmployeeRole::Salesman);
    std::string err;
    if (!system_.updateEmployee(id, std::move(updated), &err)) {
        MessageBoxW(hwnd_, winutils::utf8ToWide(err).c_str(), L"更新失败", MB_OK | MB_ICONERROR);
        return;
    }
    dirty_ = true;
    if ((wasSalesman || isSalesman) && hasAnySalesManager()) {
        statusHint_ = L"提示：销售员变动后可通过“员工管理 -> 同步所有销售经理部门业绩”更新业绩";
    } else {
        statusHint_.clear();
    }
    refreshDepartmentFilter();
    refreshTable();
}

void MainWindow::onDeleteEmployee() {
    int id = getSelectedEmployeeId();
    if (id < 0) {
        MessageBoxW(hwnd_, L"请先在表格中选中要删除的员工行。", L"提示", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const Employee* existing = system_.searchEmployee(id);
    if (!existing) {
        return;
    }
    const bool wasSalesman = (existing->getRoleType() == EmployeeRole::Salesman);
    std::wstring prompt = L"确定要删除员工 [" + std::to_wstring(existing->getId()) + L" - " +
                          winutils::utf8ToWide(existing->getName()) + L"] 吗？此操作不可撤销。";
    if (MessageBoxW(hwnd_, prompt.c_str(), L"确认删除", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }
    if (system_.deleteEmployee(id)) {
        dirty_ = true;
        if (wasSalesman && hasAnySalesManager()) {
            statusHint_ = L"提示：销售员变动后可通过“员工管理 -> 同步所有销售经理部门业绩”更新业绩";
        } else {
            statusHint_.clear();
        }
        refreshDepartmentFilter();
        refreshTable();
    }
}

void MainWindow::onRefreshSalesManagers() {
    int updated = system_.refreshAllSalesManagers();
    statusHint_.clear();
    if (updated > 0) {
        dirty_ = true;
        refreshTable();
        std::wstring msg = L"已同步更新 " + std::to_wstring(updated) + L" 名销售经理的部门总销售额。";
        MessageBoxW(hwnd_, msg.c_str(), L"同步完成", MB_OK | MB_ICONINFORMATION);
    } else {
        refreshTable();
        MessageBoxW(hwnd_, L"所有销售经理的部门总销售额已为最新值，无需更新。", L"同步完成", MB_OK | MB_ICONINFORMATION);
    }
}

void MainWindow::onShowStatistics() {
    auto stats = system_.computeStatistics();
    StatisticsDialog::show(hwnd_, hInstance_, stats);
}

void MainWindow::onOpenFile() {
    if (dirty_) {
        int choice = MessageBoxW(
            hwnd_,
            L"当前数据尚未保存，打开新文件前是否保存？",
            L"未保存提示",
            MB_YESNOCANCEL | MB_ICONQUESTION);
        if (choice == IDCANCEL) {
            return;
        }
        if (choice == IDYES && !onSaveFile(false)) {
            return;
        }
    }

    wchar_t filePath[MAX_PATH] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd_;
    ofn.lpstrFilter = L"员工数据文件 (*.dat;*.tsv;*.txt)\0*.dat;*.tsv;*.txt\0所有文件 (*.*)\0*.*\0";
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (!GetOpenFileNameW(&ofn)) {
        return;
    }
    std::string pathUtf8 = winutils::wideToUtf8(filePath);
    std::string err;
    if (!system_.loadFromFile(pathUtf8, &err)) {
        MessageBoxW(hwnd_, winutils::utf8ToWide(err).c_str(), L"读取失败", MB_OK | MB_ICONERROR);
        return;
    }
    currentFilePath_ = pathUtf8;
    statusHint_.clear();
    dirty_ = false;
    refreshDepartmentFilter();
    refreshTable();
}

bool MainWindow::onSaveFile(bool saveAs) {
    std::string targetPath = currentFilePath_;
    if (saveAs || targetPath.empty()) {
        wchar_t filePath[MAX_PATH] = L"employees.dat";
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd_;
        ofn.lpstrFilter = L"员工数据文件 (*.dat)\0*.dat\0文本文件 (*.txt)\0*.txt\0所有文件 (*.*)\0*.*\0";
        ofn.lpstrFile = filePath;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrDefExt = L"dat";
        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

        if (!GetSaveFileNameW(&ofn)) {
            return false;
        }
        targetPath = winutils::wideToUtf8(filePath);
    }

    std::string err;
    if (!system_.saveToFile(targetPath, &err)) {
        MessageBoxW(hwnd_, winutils::utf8ToWide(err).c_str(), L"保存失败", MB_OK | MB_ICONERROR);
        return false;
    }
    currentFilePath_ = targetPath;
    dirty_ = false;
    refreshTable();
    MessageBoxW(hwnd_, (L"数据已成功保存到：\n" + winutils::utf8ToWide(targetPath)).c_str(),
                L"保存成功", MB_OK | MB_ICONINFORMATION);
    return true;
}

void MainWindow::onLoadSampleData() {
    if (!system_.getAllEmployees().empty()) {
        if (MessageBoxW(hwnd_, L"加载示例数据将替换当前内存中的员工列表，是否继续？",
                        L"加载示例数据", MB_YESNO | MB_ICONQUESTION) != IDYES) {
            return;
        }
    }
    system_.seedSampleData();
    currentFilePath_.clear();
    statusHint_.clear();
    dirty_ = true;
    onResetFilters();
}

void MainWindow::onResetFilters() {
    SetWindowTextW(keywordEdit_, L"");
    SendMessageW(roleCombo_, CB_SETCURSEL, 0, 0);
    SendMessageW(genderCombo_, CB_SETCURSEL, 0, 0);
    refreshDepartmentFilter();
    SendMessageW(deptCombo_, CB_SETCURSEL, 0, 0);
    refreshTable();
}

void MainWindow::onColumnClick(int colIndex) {
    if (colIndex < 0 || colIndex >= kColCount || kColumns[colIndex].sortFieldIndex < 0) {
        return;
    }
    SortField clicked = static_cast<SortField>(kColumns[colIndex].sortFieldIndex);
    if (sortField_ == clicked) {
        sortAscending_ = !sortAscending_;
    } else {
        sortField_ = clicked;
        sortAscending_ = true;
    }
    updateColumnHeaders();
    refreshTable();
}

LRESULT CALLBACK MainWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MainWindow* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    if (!self) {
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    switch (msg) {
        case WM_CREATE:
            self->createMenuBar(hwnd);
            self->createControls(hwnd);
            self->system_.seedSampleData();
            self->refreshDepartmentFilter();
            self->refreshTable();
            return 0;

        case WM_SIZE:
            self->layoutControls(LOWORD(lParam), HIWORD(lParam));
            return 0;

        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            int minW = self->S(960);
            int minH = self->S(540);
            winutils::fitSizeToWorkArea(minW, minH, hwnd);
            mmi->ptMinTrackSize.x = minW;
            mmi->ptMinTrackSize.y = minH;
            return 0;
        }

        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            const int code = HIWORD(wParam);
            switch (id) {
                case IDM_EMP_ADD:               self->onAddEmployee(); return 0;
                case IDM_EMP_EDIT:              self->onEditEmployee(); return 0;
                case IDM_EMP_DELETE:            self->onDeleteEmployee(); return 0;
                case IDM_EMP_REFRESH_SALES_MGR: self->onRefreshSalesManagers(); return 0;
                case IDM_VIEW_STATS:            self->onShowStatistics(); return 0;
                case IDM_FILE_OPEN:    self->onOpenFile(); return 0;
                case IDM_FILE_SAVE:    self->onSaveFile(false); return 0;
                case IDM_FILE_SAVE_AS: self->onSaveFile(true); return 0;
                case IDM_FILE_SAMPLE:  self->onLoadSampleData(); return 0;
                case IDM_FILE_EXIT:    PostMessageW(hwnd, WM_CLOSE, 0, 0); return 0;
                case IDC_RESET_FILTER_BTN: self->onResetFilters(); return 0;
                case IDC_KEYWORD_EDIT:
                    if (code == EN_CHANGE) self->refreshTable();
                    return 0;
                case IDC_ROLE_FILTER:
                case IDC_GENDER_FILTER:
                case IDC_DEPT_FILTER:
                    if (code == CBN_SELCHANGE) self->refreshTable();
                    return 0;
            }
            break;
        }

        case WM_NOTIFY: {
            auto* hdr = reinterpret_cast<NMHDR*>(lParam);
            if (hdr && hdr->idFrom == IDC_EMPLOYEE_LIST) {
                if (hdr->code == LVN_COLUMNCLICK) {
                    auto* nmlv = reinterpret_cast<NMLISTVIEW*>(lParam);
                    self->onColumnClick(nmlv->iSubItem);
                    return 0;
                }
                if (hdr->code == NM_DBLCLK) {
                    self->onEditEmployee();
                    return 0;
                }
            }
            break;
        }

        case WM_CLOSE:
            if (self->dirty_) {
                int choice = MessageBoxW(
                    hwnd,
                    L"当前数据尚未保存，是否保存后再退出？",
                    L"退出确认",
                    MB_YESNOCANCEL | MB_ICONQUESTION);
                if (choice == IDCANCEL) return 0;
                if (choice == IDYES && !self->onSaveFile(false)) return 0;
            }
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
