#ifndef SALESMAN_H
#define SALESMAN_H

#include "Employee.h"

class Salesman : public virtual Employee {
protected:
    double salesAmount_ = 0.0;
    double commissionRate_ = 0.04;

public:
    static constexpr double kDefaultCommissionRate = 0.04;

    Salesman() = default;
    Salesman(int id,
             const std::string& name,
             char gender,
             const std::string& department,
             const std::string& level,
             double salesAmount = 0.0,
             double commissionRate = kDefaultCommissionRate);

    double getSalesAmount() const { return salesAmount_; }
    double getCommissionRate() const { return commissionRate_; }
    void setSalesAmount(double amount) { salesAmount_ = amount; }
    void setCommissionRate(double rate) { commissionRate_ = rate; }

    double calculateSalary() const override;
    EmployeeRole getRoleType() const override { return EmployeeRole::Salesman; }
    std::string getRoleName() const override { return roleToDisplayName(EmployeeRole::Salesman); }
    std::string getSalaryDetail() const override;
    std::unique_ptr<Employee> clone() const override;
};

#endif // SALESMAN_H
