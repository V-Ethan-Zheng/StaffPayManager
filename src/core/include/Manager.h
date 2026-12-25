#ifndef MANAGER_H
#define MANAGER_H

#include "Employee.h"

class Manager : public virtual Employee {
protected:
    double fixedMonthlySalary_ = 8000.0;

public:
    static constexpr double kDefaultFixedSalary = 8000.0;

    Manager() = default;
    Manager(int id,
            const std::string& name,
            char gender,
            const std::string& department,
            const std::string& level,
            double fixedMonthlySalary = kDefaultFixedSalary);

    double getFixedMonthlySalary() const { return fixedMonthlySalary_; }
    void setFixedMonthlySalary(double salary) { fixedMonthlySalary_ = salary; }

    double calculateSalary() const override;
    EmployeeRole getRoleType() const override { return EmployeeRole::Manager; }
    std::string getRoleName() const override { return roleToDisplayName(EmployeeRole::Manager); }
    std::string getSalaryDetail() const override;
    std::unique_ptr<Employee> clone() const override;
};

#endif // MANAGER_H
