#include "Manager.h"

#include <iomanip>
#include <sstream>

Manager::Manager(int id,
                 const std::string& name,
                 char gender,
                 const std::string& department,
                 const std::string& level,
                 double fixedMonthlySalary)
    : Employee(id, name, gender, department, level),
      fixedMonthlySalary_(fixedMonthlySalary) {}

double Manager::calculateSalary() const {
    return fixedMonthlySalary_;
}

std::string Manager::getSalaryDetail() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2)
        << "固定月薪 ¥" << fixedMonthlySalary_;
    return oss.str();
}

std::unique_ptr<Employee> Manager::clone() const {
    return std::make_unique<Manager>(*this);
}
