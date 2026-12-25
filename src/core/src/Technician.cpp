#include "Technician.h"

#include <iomanip>
#include <sstream>

Technician::Technician(int id,
                       const std::string& name,
                       char gender,
                       const std::string& department,
                       const std::string& level,
                       double workHours,
                       double hourlyRate)
    : Employee(id, name, gender, department, level),
      workHours_(workHours),
      hourlyRate_(hourlyRate) {}

double Technician::calculateSalary() const {
    return workHours_ * hourlyRate_;
}

std::string Technician::getSalaryDetail() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << workHours_ << "h × "
        << std::setprecision(2) << "¥" << hourlyRate_ << "/h";
    return oss.str();
}

std::unique_ptr<Employee> Technician::clone() const {
    return std::make_unique<Technician>(*this);
}
