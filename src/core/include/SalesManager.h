#ifndef SALESMANAGER_H
#define SALESMANAGER_H

#include "Manager.h"
#include "Salesman.h"

class SalesManager : public Manager, public Salesman {
private:
    double departmentSales_ = 0.0;
    double deptCommissionRate_ = 0.005;

public:
    static constexpr double kDefaultBaseSalary = 5000.0;
    static constexpr double kDefaultDeptCommissionRate = 0.005;

    SalesManager() = default;
    SalesManager(int id,
                 const std::string& name,
                 char gender,
                 const std::string& department,
                 const std::string& level,
                 double baseSalary = kDefaultBaseSalary,
                 double departmentSales = 0.0,
                 double deptCommissionRate = kDefaultDeptCommissionRate);

    double getBaseSalary() const { return fixedMonthlySalary_; }
    void setBaseSalary(double salary) { fixedMonthlySalary_ = salary; }

    double getDepartmentSales() const { return departmentSales_; }
    void setDepartmentSales(double sales) { departmentSales_ = sales; }

    double getDeptCommissionRate() const { return deptCommissionRate_; }
    void setDeptCommissionRate(double rate) { deptCommissionRate_ = rate; }

    double calculateSalary() const override;
    EmployeeRole getRoleType() const override { return EmployeeRole::SalesManager; }
    std::string getRoleName() const override { return roleToDisplayName(EmployeeRole::SalesManager); }
    std::string getSalaryDetail() const override;
    std::unique_ptr<Employee> clone() const override;
};

#endif // SALESMANAGER_H
