#include "Salesman.h"

#include <iomanip>
#include <sstream>

Salesman::Salesman(int id,
                   const std::string& name,
                   char gender,
                   const std::string& department,
                   const std::string& level,
                   double salesAmount,
                   double commissionRate)
    : Employee(id, name, gender, department, level),
      salesAmount_(salesAmount),
      commissionRate_(commissionRate) {}

double Salesman::calculateSalary() const {
    return salesAmount_ * commissionRate_;
}

std::string Salesman::getSalaryDetail() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2)
        << "销售额 ¥" << salesAmount_
        << " × " << (commissionRate_ * 100.0) << "%";
    return oss.str();
}

std::unique_ptr<Employee> Salesman::clone() const {
    return std::make_unique<Salesman>(*this);
}
