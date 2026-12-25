#include "EmployeeDialog.h"

#include "Manager.h"
#include "SalesManager.h"
#include "Salesman.h"
#include "Technician.h"
#include "WinUtils.h"

#include <commctrl.h>

#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace {

constexpr wchar_t kEmployeeDialogClass[] = L"StaffPayManagerEmployeeDialogClass";

enum ControlId {
    IDC_ID_EDIT = 2001,
    IDC_NAME_EDIT,
    IDC_GENDER_COMBO,
    IDC_ROLE_COMBO,
    IDC_DEPT_EDIT,
    IDC_LEVEL_EDIT,
    IDC_PARAM1_EDIT,
    IDC_PARAM2_EDIT,
    IDC_PARAM3_EDIT,
    IDC_SUM_DEPT_SALES_BTN,
    IDC_OK_BTN = IDOK,
    IDC_CANCEL_BTN = IDCANCEL
};

bool parseDoubleStrict(const std::string& raw, double& outVal) {
    if (raw.empty()) {
        return false;
    }
    try {
        size_t pos = 0;
        double v = std::stod(raw, &pos);
        while (pos < raw.size() && raw[pos] == ' ') ++pos;
        if (pos != raw.size() || !std::isfinite(v)) return false;
        outVal = v;
        return true;
    } catch (...) {
        return false;
    }
}

std::wstring formatPercentTrimmed(double pct) {
    std::wostringstream oss;
    oss << std::fixed << std::setprecision(6) << pct;
    std::wstring s = oss.str();
    size_t dotPos = s.find(L'.');
    if (dotPos != std::wstring::npos) {
        size_t minLen = dotPos + 3; // 至少保留两位小数
        while (s.size() > minLen && s.back() == L'0') {
            s.pop_back();
        }
    }
    return s;
}

bool parseIntStrict(const std::string& raw, int& outVal) {
    if (raw.empty()) {
        return false;
    }
    try {
        size_t pos = 0;
        int v = std::stoi(raw, &pos);
        while (pos < raw.size() && raw[pos] == ' ') ++pos;
        if (pos != raw.size()) return false;
        outVal = v;
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace

std::unique_ptr<Employee> EmployeeDialog::showAdd(HWND parent,
                                                  HINSTANCE hInstance,
                                                  const EmployeeSystem& system) {
    EmployeeDialog dlg(parent, hInstance, system, nullptr);
    return dlg.runModal();
}

std::unique_ptr<Employee> EmployeeDialog::showEdit(HWND parent,
                                                   HINSTANCE hInstance,
                                                   const EmployeeSystem& system,
                                                   const Employee& existing) {
    EmployeeDialog dlg(parent, hInstance, system, &existing);
    return dlg.runModal();
}

EmployeeDialog::EmployeeDialog(HWND parent,
                               HINSTANCE hInstance,
                               const EmployeeSystem& system,
                               const Employee* existing)
    : parent_(parent),
      hInstance_(hInstance),
      system_(system),
      existing_(existing) {
    dpi_ = winutils::getDpi(parent);
    uiFont_ = winutils::createUiFont(9, false, dpi_);
    boldFont_ = winutils::createUiFont(10, true, dpi_);
}

EmployeeDialog::~EmployeeDialog() {
    if (uiFont_) DeleteObject(uiFont_);
    if (boldFont_) DeleteObject(boldFont_);
}

int EmployeeDialog::S(int px) const {
    return winutils::scaleDpi(px, dpi_);
}

std::unique_ptr<Employee> EmployeeDialog::runModal() {
    WNDCLASSW wc{};
    if (!GetClassInfoW(hInstance_, kEmployeeDialogClass, &wc)) {
        wc.lpfnWndProc = EmployeeDialog::WndProc;
        wc.hInstance = hInstance_;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.lpszClassName = kEmployeeDialogClass;
        RegisterClassW(&wc);
    }

    const DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME;
    const DWORD exStyle = WS_EX_DLGMODALFRAME;
    RECT rc{0, 0, S(504), S(478)};
    AdjustWindowRectEx(&rc, style, FALSE, exStyle);

    const wchar_t* title = existing_ ? L"编辑员工信息" : L"添加新员工";
    hwnd_ = CreateWindowExW(
        exStyle,
        kEmployeeDialogClass,
        title,
        style,
        CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
        parent_, nullptr, hInstance_, this);

    if (!hwnd_) {
        return nullptr;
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
    return std::move(result_);
}

void EmployeeDialog::createControls(HWND hwnd) {
    // 基本信息分组
    CreateWindowW(L"BUTTON", L"基本信息", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                  S(16), S(14), S(472), S(204), hwnd, nullptr, hInstance_, nullptr);

    CreateWindowW(L"STATIC", L"员工编号:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                  S(32), S(46), S(80), S(26), hwnd, nullptr, hInstance_, nullptr);
    idEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER,
                              S(118), S(46), S(124), S(26), hwnd, reinterpret_cast<HMENU>(IDC_ID_EDIT), hInstance_, nullptr);

    CreateWindowW(L"STATIC", L"性别:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                  S(264), S(46), S(48), S(26), hwnd, nullptr, hInstance_, nullptr);
    genderCombo_ = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                                 S(318), S(46), S(152), S(140), hwnd, reinterpret_cast<HMENU>(IDC_GENDER_COMBO), hInstance_, nullptr);
    SendMessageW(genderCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"男 (M)"));
    SendMessageW(genderCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"女 (F)"));

    CreateWindowW(L"STATIC", L"员工姓名:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                  S(32), S(84), S(80), S(26), hwnd, nullptr, hInstance_, nullptr);
    nameEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                S(118), S(84), S(352), S(26), hwnd, reinterpret_cast<HMENU>(IDC_NAME_EDIT), hInstance_, nullptr);

    CreateWindowW(L"STATIC", L"岗位类型:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                  S(32), S(122), S(80), S(26), hwnd, nullptr, hInstance_, nullptr);
    roleCombo_ = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                               S(118), S(122), S(352), S(180), hwnd, reinterpret_cast<HMENU>(IDC_ROLE_COMBO), hInstance_, nullptr);
    SendMessageW(roleCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"经理 (固定月薪)"));
    SendMessageW(roleCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"技术人员 (工时 × 时薪)"));
    SendMessageW(roleCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"销售人员 (销售额 × 提成比例)"));
    SendMessageW(roleCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"销售经理 (底薪 + 部门业绩提成)"));

    CreateWindowW(L"STATIC", L"所属部门:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                  S(32), S(160), S(80), S(26), hwnd, nullptr, hInstance_, nullptr);
    deptEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                S(118), S(160), S(144), S(26), hwnd, reinterpret_cast<HMENU>(IDC_DEPT_EDIT), hInstance_, nullptr);

    CreateWindowW(L"STATIC", L"职级/级别:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                  S(274), S(160), S(74), S(26), hwnd, nullptr, hInstance_, nullptr);
    levelEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                 S(352), S(160), S(118), S(26), hwnd, reinterpret_cast<HMENU>(IDC_LEVEL_EDIT), hInstance_, nullptr);

    // 薪资参数分组
    salaryGroup_ = CreateWindowW(L"BUTTON", L"岗位薪资参数", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                                 S(16), S(230), S(472), S(186), hwnd, nullptr, hInstance_, nullptr);

    param1Label_ = CreateWindowW(L"STATIC", L"参数1:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                                 S(32), S(262), S(142), S(26), hwnd, nullptr, hInstance_, nullptr);
    param1Edit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                  S(180), S(262), S(144), S(26), hwnd, reinterpret_cast<HMENU>(IDC_PARAM1_EDIT), hInstance_, nullptr);

    param2Label_ = CreateWindowW(L"STATIC", L"参数2:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                                 S(32), S(300), S(142), S(26), hwnd, nullptr, hInstance_, nullptr);
    param2Edit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                  S(180), S(300), S(144), S(26), hwnd, reinterpret_cast<HMENU>(IDC_PARAM2_EDIT), hInstance_, nullptr);

    sumDeptSalesBtn_ = CreateWindowW(L"BUTTON", L"汇总本部门业绩", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                     S(334), S(299), S(136), S(28), hwnd, reinterpret_cast<HMENU>(IDC_SUM_DEPT_SALES_BTN), hInstance_, nullptr);

    param3Label_ = CreateWindowW(L"STATIC", L"参数3:", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                                 S(32), S(338), S(142), S(26), hwnd, nullptr, hInstance_, nullptr);
    param3Edit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                  S(180), S(338), S(144), S(26), hwnd, reinterpret_cast<HMENU>(IDC_PARAM3_EDIT), hInstance_, nullptr);

    previewLabel_ = CreateWindowW(L"STATIC", L"预计实发月薪：¥0.00", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                                  S(32), S(376), S(438), S(26), hwnd, nullptr, hInstance_, nullptr);

    // 底部确认/取消按钮
    CreateWindowW(L"BUTTON", L"确定保存", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                  S(270), S(430), S(104), S(32), hwnd, reinterpret_cast<HMENU>(IDC_OK_BTN), hInstance_, nullptr);
    CreateWindowW(L"BUTTON", L"取消", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                  S(384), S(430), S(104), S(32), hwnd, reinterpret_cast<HMENU>(IDC_CANCEL_BTN), hInstance_, nullptr);

    winutils::applyFontToChildren(hwnd, uiFont_);
    SendMessageW(previewLabel_, WM_SETFONT, reinterpret_cast<WPARAM>(boldFont_), TRUE);
}

void EmployeeDialog::populateInitialValues() {
    if (!existing_) {
        SetWindowTextW(idEdit_, std::to_wstring(system_.getNextAvailableId()).c_str());
        SendMessageW(genderCombo_, CB_SETCURSEL, 0, 0);
        SendMessageW(roleCombo_, CB_SETCURSEL, 0, 0);
        updateRoleFields();
        return;
    }

    SetWindowTextW(idEdit_, std::to_wstring(existing_->getId()).c_str());
    winutils::setWindowTextUtf8(nameEdit_, existing_->getName());
    SendMessageW(genderCombo_, CB_SETCURSEL, existing_->getGender() == 'F' ? 1 : 0, 0);
    SendMessageW(roleCombo_, CB_SETCURSEL, static_cast<WPARAM>(existing_->getRoleType()), 0);
    winutils::setWindowTextUtf8(deptEdit_, existing_->getDepartment());
    winutils::setWindowTextUtf8(levelEdit_, existing_->getLevel());

    updateRoleFields();

    switch (existing_->getRoleType()) {
        case EmployeeRole::Manager: {
            const auto* m = dynamic_cast<const Manager*>(existing_);
            if (m) SetWindowTextW(param1Edit_, winutils::formatNumber(m->getFixedMonthlySalary(), 2).c_str());
            break;
        }
        case EmployeeRole::Technician: {
            const auto* t = dynamic_cast<const Technician*>(existing_);
            if (t) {
                SetWindowTextW(param1Edit_, winutils::formatNumber(t->getWorkHours(), 1).c_str());
                SetWindowTextW(param2Edit_, winutils::formatNumber(t->getHourlyRate(), 2).c_str());
            }
            break;
        }
        case EmployeeRole::Salesman: {
            const auto* s = dynamic_cast<const Salesman*>(existing_);
            if (s) {
                SetWindowTextW(param1Edit_, winutils::formatNumber(s->getSalesAmount(), 2).c_str());
                SetWindowTextW(param2Edit_, formatPercentTrimmed(s->getCommissionRate() * 100.0).c_str());
            }
            break;
        }
        case EmployeeRole::SalesManager: {
            const auto* sm = dynamic_cast<const SalesManager*>(existing_);
            if (sm) {
                SetWindowTextW(param1Edit_, winutils::formatNumber(sm->getBaseSalary(), 2).c_str());
                SetWindowTextW(param2Edit_, winutils::formatNumber(sm->getDepartmentSales(), 2).c_str());
                SetWindowTextW(param3Edit_, formatPercentTrimmed(sm->getDeptCommissionRate() * 100.0).c_str());
            }
            break;
        }
    }
    updateSalaryPreview();
}

void EmployeeDialog::updateRoleFields() {
    int roleIdx = static_cast<int>(SendMessageW(roleCombo_, CB_GETCURSEL, 0, 0));
    if (roleIdx < 0) roleIdx = 0;

    auto setVisible = [](HWND h, bool show) {
        ShowWindow(h, show ? SW_SHOW : SW_HIDE);
    };

    switch (static_cast<EmployeeRole>(roleIdx)) {
        case EmployeeRole::Manager:
            SetWindowTextW(param1Label_, L"固定月薪 (元):");
            SetWindowTextW(param1Edit_, L"8000.00");
            setVisible(param1Label_, true);
            setVisible(param1Edit_, true);
            setVisible(param2Label_, false);
            setVisible(param2Edit_, false);
            setVisible(param3Label_, false);
            setVisible(param3Edit_, false);
            setVisible(sumDeptSalesBtn_, false);
            break;

        case EmployeeRole::Technician:
            SetWindowTextW(param1Label_, L"月工作小时 (h):");
            SetWindowTextW(param1Edit_, L"160.0");
            SetWindowTextW(param2Label_, L"时薪标准 (元/h):");
            SetWindowTextW(param2Edit_, L"100.00");
            setVisible(param1Label_, true);
            setVisible(param1Edit_, true);
            setVisible(param2Label_, true);
            setVisible(param2Edit_, true);
            setVisible(param3Label_, false);
            setVisible(param3Edit_, false);
            setVisible(sumDeptSalesBtn_, false);
            break;

        case EmployeeRole::Salesman:
            SetWindowTextW(param1Label_, L"当月销售额 (元):");
            SetWindowTextW(param1Edit_, L"100000.00");
            SetWindowTextW(param2Label_, L"个人提成比例 (%):");
            SetWindowTextW(param2Edit_, L"4.00");
            setVisible(param1Label_, true);
            setVisible(param1Edit_, true);
            setVisible(param2Label_, true);
            setVisible(param2Edit_, true);
            setVisible(param3Label_, false);
            setVisible(param3Edit_, false);
            setVisible(sumDeptSalesBtn_, false);
            break;

        case EmployeeRole::SalesManager:
            SetWindowTextW(param1Label_, L"固定底薪 (元):");
            SetWindowTextW(param1Edit_, L"5000.00");
            SetWindowTextW(param2Label_, L"部门总销售额 (元):");
            SetWindowTextW(param2Edit_, L"0.00");
            SetWindowTextW(param3Label_, L"部门提成比例 (%):");
            SetWindowTextW(param3Edit_, L"0.50");
            setVisible(param1Label_, true);
            setVisible(param1Edit_, true);
            setVisible(param2Label_, true);
            setVisible(param2Edit_, true);
            setVisible(param3Label_, true);
            setVisible(param3Edit_, true);
            setVisible(sumDeptSalesBtn_, true);
            break;
    }
    updateSalaryPreview();
}

void EmployeeDialog::updateSalaryPreview() {
    int roleIdx = static_cast<int>(SendMessageW(roleCombo_, CB_GETCURSEL, 0, 0));
    double p1 = 0.0, p2 = 0.0, p3 = 0.0;
    bool valid = false;
    double salary = 0.0;

    switch (static_cast<EmployeeRole>(roleIdx)) {
        case EmployeeRole::Manager:
            valid = parseDoubleStrict(winutils::getWindowTextUtf8(param1Edit_), p1) && p1 >= 0.0;
            salary = p1;
            break;
        case EmployeeRole::Technician:
            valid = parseDoubleStrict(winutils::getWindowTextUtf8(param1Edit_), p1) &&
                    parseDoubleStrict(winutils::getWindowTextUtf8(param2Edit_), p2) &&
                    p1 >= 0.0 && p2 >= 0.0;
            salary = p1 * p2;
            break;
        case EmployeeRole::Salesman:
            valid = parseDoubleStrict(winutils::getWindowTextUtf8(param1Edit_), p1) &&
                    parseDoubleStrict(winutils::getWindowTextUtf8(param2Edit_), p2) &&
                    p1 >= 0.0 && p2 >= 0.0 && p2 <= 100.0;
            salary = p1 * (p2 / 100.0);
            break;
        case EmployeeRole::SalesManager:
            valid = parseDoubleStrict(winutils::getWindowTextUtf8(param1Edit_), p1) &&
                    parseDoubleStrict(winutils::getWindowTextUtf8(param2Edit_), p2) &&
                    parseDoubleStrict(winutils::getWindowTextUtf8(param3Edit_), p3) &&
                    p1 >= 0.0 && p2 >= 0.0 && p3 >= 0.0 && p3 <= 100.0;
            salary = p1 + p2 * (p3 / 100.0);
            break;
    }

    if (valid) {
        std::wstring text = L"预计实发月薪：" + winutils::formatCurrency(salary);
        SetWindowTextW(previewLabel_, text.c_str());
    } else {
        SetWindowTextW(previewLabel_, L"预计实发月薪：（请输入合法的非负数值）");
    }
}

void EmployeeDialog::handleSumDepartmentSales() {
    std::string dept = winutils::getWindowTextUtf8(deptEdit_);
    if (dept.empty()) {
        MessageBoxW(hwnd_, L"请先在上方填写“所属部门”名称，再汇总该部门销售员业绩。", L"提示", MB_OK | MB_ICONINFORMATION);
        return;
    }
    double total = system_.computeDepartmentSales(dept);
    SetWindowTextW(param2Edit_, winutils::formatNumber(total, 2).c_str());
    updateSalaryPreview();
}

bool EmployeeDialog::tryBuildEmployee(std::unique_ptr<Employee>& outEmp, std::wstring& outError) const {
    int id = 0;
    if (!parseIntStrict(winutils::getWindowTextUtf8(idEdit_), id) || id <= 0) {
        outError = L"员工编号必须是正整数。";
        return false;
    }

    std::string name = winutils::getWindowTextUtf8(nameEdit_);
    if (name.empty()) {
        outError = L"员工姓名不能为空。";
        return false;
    }

    int genderIdx = static_cast<int>(SendMessageW(genderCombo_, CB_GETCURSEL, 0, 0));
    char gender = (genderIdx == 1) ? 'F' : 'M';
    std::string dept = winutils::getWindowTextUtf8(deptEdit_);
    std::string level = winutils::getWindowTextUtf8(levelEdit_);
    if (dept.empty()) {
        outError = L"所属部门不能为空。";
        return false;
    }
    if (level.empty()) {
        level = "普通";
    }

    int roleIdx = static_cast<int>(SendMessageW(roleCombo_, CB_GETCURSEL, 0, 0));
    double p1 = 0.0, p2 = 0.0, p3 = 0.0;

    switch (static_cast<EmployeeRole>(roleIdx)) {
        case EmployeeRole::Manager:
            if (!parseDoubleStrict(winutils::getWindowTextUtf8(param1Edit_), p1) || p1 < 0.0) {
                outError = L"固定月薪必须为非负数字。";
                return false;
            }
            outEmp = std::make_unique<Manager>(id, name, gender, dept, level, p1);
            return true;

        case EmployeeRole::Technician:
            if (!parseDoubleStrict(winutils::getWindowTextUtf8(param1Edit_), p1) || p1 < 0.0 ||
                !parseDoubleStrict(winutils::getWindowTextUtf8(param2Edit_), p2) || p2 < 0.0) {
                outError = L"月工作小时与时薪必须为非负数字。";
                return false;
            }
            outEmp = std::make_unique<Technician>(id, name, gender, dept, level, p1, p2);
            return true;

        case EmployeeRole::Salesman:
            if (!parseDoubleStrict(winutils::getWindowTextUtf8(param1Edit_), p1) || p1 < 0.0 ||
                !parseDoubleStrict(winutils::getWindowTextUtf8(param2Edit_), p2) || p2 < 0.0 || p2 > 100.0) {
                outError = L"销售额必须为非负数字，提成比例应在 0~100% 之间。";
                return false;
            }
            outEmp = std::make_unique<Salesman>(id, name, gender, dept, level, p1, p2 / 100.0);
            return true;

        case EmployeeRole::SalesManager:
            if (!parseDoubleStrict(winutils::getWindowTextUtf8(param1Edit_), p1) || p1 < 0.0 ||
                !parseDoubleStrict(winutils::getWindowTextUtf8(param2Edit_), p2) || p2 < 0.0 ||
                !parseDoubleStrict(winutils::getWindowTextUtf8(param3Edit_), p3) || p3 < 0.0 || p3 > 100.0) {
                outError = L"底薪与部门销售额必须为非负数字，部门提成比例应在 0~100% 之间。";
                return false;
            }
            outEmp = std::make_unique<SalesManager>(id, name, gender, dept, level, p1, p2, p3 / 100.0);
            return true;
    }

    outError = L"未知的岗位类型。";
    return false;
}

LRESULT CALLBACK EmployeeDialog::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    EmployeeDialog* self = reinterpret_cast<EmployeeDialog*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<EmployeeDialog*>(cs->lpCreateParams);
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
            self->populateInitialValues();
            return 0;

        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            const int code = HIWORD(wParam);
            if (id == IDC_ROLE_COMBO && code == CBN_SELCHANGE) {
                self->updateRoleFields();
                return 0;
            }
            if ((id == IDC_PARAM1_EDIT || id == IDC_PARAM2_EDIT || id == IDC_PARAM3_EDIT) &&
                code == EN_CHANGE) {
                self->updateSalaryPreview();
                return 0;
            }
            if (id == IDC_SUM_DEPT_SALES_BTN && code == BN_CLICKED) {
                self->handleSumDepartmentSales();
                return 0;
            }
            if (id == IDC_OK_BTN) {
                std::unique_ptr<Employee> built;
                std::wstring err;
                if (!self->tryBuildEmployee(built, err)) {
                    MessageBoxW(hwnd, err.c_str(), L"输入校验失败", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                self->result_ = std::move(built);
                self->finished_ = true;
                return 0;
            }
            if (id == IDC_CANCEL_BTN) {
                self->result_.reset();
                self->finished_ = true;
                return 0;
            }
            break;
        }

        case WM_CLOSE:
            self->result_.reset();
            self->finished_ = true;
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
