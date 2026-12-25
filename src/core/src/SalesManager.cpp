#include "SalesManager.h"

#include <iomanip>
#include <sstream>

SalesManager::SalesManager(int id,
                           const std::string& name,
                           char gender,
                           const std::string& department,
                           const std::string& level,
                           double baseSalary,
                           double departmentSales,
                           double deptCommissionRate)
    : Employee(id, name, gender, department, level),
      Manager(id, name, gender, department, level, baseSalary),
      Salesman(id, name, gender, department, level, 0.0, 0.0),
      departmentSales_(departmentSales),
      deptCommissionRate_(deptCommissionRate) {}

double SalesManager::calculateSalary() const {
    return fixedMonthlySalary_ + departmentSales_ * deptCommissionRate_;
}

std::string SalesManager::getSalaryDetail() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2)
        << "底薪 ¥" << fixedMonthlySalary_
        << " + 部门业绩 ¥" << departmentSales_
        << " × " << (deptCommissionRate_ * 100.0) << "%";
    return oss.str();
}

std::unique_ptr<Employee> SalesManager::clone() const {
    return std::make_unique<SalesManager>(*this);
}
