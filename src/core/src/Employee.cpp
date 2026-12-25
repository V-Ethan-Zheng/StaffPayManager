#include "Employee.h"

#include <iomanip>
#include <iostream>
#include <utility>

std::string roleToCode(EmployeeRole role) {
    switch (role) {
        case EmployeeRole::Manager: return "Manager";
        case EmployeeRole::Technician: return "Technician";
        case EmployeeRole::Salesman: return "Salesman";
        case EmployeeRole::SalesManager: return "SalesManager";
    }
    return "Unknown";
}

std::string roleToDisplayName(EmployeeRole role) {
    switch (role) {
        case EmployeeRole::Manager: return "经理";
        case EmployeeRole::Technician: return "技术人员";
        case EmployeeRole::Salesman: return "销售人员";
        case EmployeeRole::SalesManager: return "销售经理";
    }
    return "未知";
}

bool roleFromCode(const std::string& code, EmployeeRole& outRole) {
    if (code == "Manager") {
        outRole = EmployeeRole::Manager;
        return true;
    }
    if (code == "Technician") {
        outRole = EmployeeRole::Technician;
        return true;
    }
    if (code == "Salesman") {
        outRole = EmployeeRole::Salesman;
        return true;
    }
    if (code == "SalesManager") {
        outRole = EmployeeRole::SalesManager;
        return true;
    }
    return false;
}

namespace {
char normalizeGenderChar(char gender) {
    return (gender == 'F' || gender == 'f') ? 'F' : 'M';
}
} // namespace

Employee::Employee(int id,
                   std::string name,
                   char gender,
                   std::string department,
                   std::string level)
    : id_(id),
      name_(std::move(name)),
      gender_(normalizeGenderChar(gender)),
      department_(std::move(department)),
      level_(std::move(level)) {}

void Employee::setGender(char gender) {
    gender_ = normalizeGenderChar(gender);
}

void Employee::display() const {
    std::cout << "编号: " << id_
              << ", 姓名: " << name_
              << ", 性别: " << (gender_ == 'M' ? "男" : "女")
              << ", 岗位: " << getRoleName()
              << ", 部门: " << department_
              << ", 级别: " << level_
              << ", 薪资构成: " << getSalaryDetail()
              << ", 实发工资: " << std::fixed << std::setprecision(2) << calculateSalary() << "元";
}
