#ifndef EMPLOYEE_H
#define EMPLOYEE_H

#include <memory>
#include <string>

enum class EmployeeRole {
    Manager = 0,
    Technician = 1,
    Salesman = 2,
    SalesManager = 3
};

std::string roleToCode(EmployeeRole role);
std::string roleToDisplayName(EmployeeRole role);
bool roleFromCode(const std::string& code, EmployeeRole& outRole);

class Employee {
protected:
    int id_ = 0;
    std::string name_;
    char gender_ = 'M';
    std::string department_;
    std::string level_;

public:
    Employee() = default;
    Employee(int id,
             std::string name,
             char gender,
             std::string department,
             std::string level);
    virtual ~Employee() = default;

    int getId() const { return id_; }
    const std::string& getName() const { return name_; }
    char getGender() const { return gender_; }
    const std::string& getDepartment() const { return department_; }
    const std::string& getLevel() const { return level_; }

    void setId(int id) { id_ = id; }
    void setName(const std::string& name) { name_ = name; }
    void setGender(char gender);
    void setDepartment(const std::string& department) { department_ = department; }
    void setLevel(const std::string& level) { level_ = level; }

    virtual double calculateSalary() const = 0;
    virtual EmployeeRole getRoleType() const = 0;
    virtual std::string getRoleName() const = 0;
    virtual std::string getSalaryDetail() const = 0;
    virtual std::unique_ptr<Employee> clone() const = 0;
    virtual void display() const;
};

#endif // EMPLOYEE_H
