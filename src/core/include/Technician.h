#ifndef TECHNICIAN_H
#define TECHNICIAN_H

#include "Employee.h"

class Technician : public virtual Employee {
private:
    double workHours_ = 160.0;
    double hourlyRate_ = 100.0;

public:
    static constexpr double kDefaultWorkHours = 160.0;
    static constexpr double kDefaultHourlyRate = 100.0;

    Technician() = default;
    Technician(int id,
               const std::string& name,
               char gender,
               const std::string& department,
               const std::string& level,
               double workHours = kDefaultWorkHours,
               double hourlyRate = kDefaultHourlyRate);

    double getWorkHours() const { return workHours_; }
    double getHourlyRate() const { return hourlyRate_; }
    void setWorkHours(double hours) { workHours_ = hours; }
    void setHourlyRate(double rate) { hourlyRate_ = rate; }

    double calculateSalary() const override;
    EmployeeRole getRoleType() const override { return EmployeeRole::Technician; }
    std::string getRoleName() const override { return roleToDisplayName(EmployeeRole::Technician); }
    std::string getSalaryDetail() const override;
    std::unique_ptr<Employee> clone() const override;
};

#endif // TECHNICIAN_H
