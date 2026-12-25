#ifndef EMPLOYEEDIALOG_H
#define EMPLOYEEDIALOG_H

#include "Employee.h"
#include "EmployeeSystem.h"

#include <windows.h>

#include <memory>

class EmployeeDialog {
public:
    static std::unique_ptr<Employee> showAdd(HWND parent,
                                             HINSTANCE hInstance,
                                             const EmployeeSystem& system);

    static std::unique_ptr<Employee> showEdit(HWND parent,
                                              HINSTANCE hInstance,
                                              const EmployeeSystem& system,
                                              const Employee& existing);

private:
    EmployeeDialog(HWND parent,
                   HINSTANCE hInstance,
                   const EmployeeSystem& system,
                   const Employee* existing);
    ~EmployeeDialog();

    std::unique_ptr<Employee> runModal();
    void createControls(HWND hwnd);
    void populateInitialValues();
    void updateRoleFields();
    void updateSalaryPreview();
    void handleSumDepartmentSales();
    bool tryBuildEmployee(std::unique_ptr<Employee>& outEmp, std::wstring& outError) const;

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    HWND parent_ = nullptr;
    HINSTANCE hInstance_ = nullptr;
    const EmployeeSystem& system_;
    const Employee* existing_ = nullptr;

    HWND hwnd_ = nullptr;
    int dpi_ = 96;
    HFONT uiFont_ = nullptr;
    HFONT boldFont_ = nullptr;

    int S(int px) const;

    HWND idEdit_ = nullptr;
    HWND nameEdit_ = nullptr;
    HWND genderCombo_ = nullptr;
    HWND roleCombo_ = nullptr;
    HWND deptEdit_ = nullptr;
    HWND levelEdit_ = nullptr;

    HWND salaryGroup_ = nullptr;
    HWND param1Label_ = nullptr;
    HWND param1Edit_ = nullptr;
    HWND param2Label_ = nullptr;
    HWND param2Edit_ = nullptr;
    HWND param3Label_ = nullptr;
    HWND param3Edit_ = nullptr;
    HWND sumDeptSalesBtn_ = nullptr;
    HWND previewLabel_ = nullptr;

    bool finished_ = false;
    std::unique_ptr<Employee> result_;
};

#endif // EMPLOYEEDIALOG_H
