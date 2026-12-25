#ifndef EMPLOYEESYSTEM_H
#define EMPLOYEESYSTEM_H

#include "Employee.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct EmployeeFilter {
    std::string keyword;                 // 模糊匹配编号 / 姓名 / 部门 / 级别
    std::optional<EmployeeRole> role;    // 空表示全部岗位
    std::optional<char> gender;          // 空表示全部性别 ('M' / 'F')
    std::string department;              // 空表示全部部门
};

enum class SortField {
    Id = 0,
    Name = 1,
    Gender = 2,
    Role = 3,
    Department = 4,
    Level = 5,
    Salary = 6
};

struct RoleStat {
    EmployeeRole role = EmployeeRole::Manager;
    int count = 0;
    double totalSalary = 0.0;
    double averageSalary() const { return count > 0 ? totalSalary / count : 0.0; }
};

struct DepartmentStat {
    std::string department;
    int count = 0;
    double totalSalary = 0.0;
    double averageSalary() const { return count > 0 ? totalSalary / count : 0.0; }
};

struct SystemStatistics {
    int totalCount = 0;
    int maleCount = 0;
    int femaleCount = 0;
    double totalSalary = 0.0;
    double averageSalary = 0.0;
    double maxSalary = 0.0;
    std::string maxSalaryEmployee;
    double minSalary = 0.0;
    std::string minSalaryEmployee;
    std::array<RoleStat, 4> roleStats{};
    std::vector<DepartmentStat> departmentStats;
};

class EmployeeSystem {
private:
    std::vector<std::unique_ptr<Employee>> employees_;

public:
    EmployeeSystem() = default;
    ~EmployeeSystem() = default;

    EmployeeSystem(const EmployeeSystem&) = delete;
    EmployeeSystem& operator=(const EmployeeSystem&) = delete;

    // 增删改查
    bool addEmployee(std::unique_ptr<Employee> emp, std::string* errorMsg = nullptr);
    bool updateEmployee(int originalId, std::unique_ptr<Employee> updated, std::string* errorMsg = nullptr);
    bool deleteEmployee(int id);
    void clear();

    Employee* searchEmployee(int id);
    const Employee* searchEmployee(int id) const;
    const Employee* searchEmployee(const std::string& name) const;

    std::vector<const Employee*> getAllEmployees() const;
    std::vector<const Employee*> queryEmployees(const EmployeeFilter& filter,
                                                SortField sortField = SortField::Id,
                                                bool ascending = true) const;
    std::vector<std::string> getUniqueDepartments() const;
    int getNextAvailableId() const;

    // 汇总指定部门所有销售人员的当月销售额（供销售经理使用）
    double computeDepartmentSales(const std::string& department) const;

    // 同步更新所有销售经理的部门总销售额，返回发生数值更新的销售经理人数
    int refreshAllSalesManagers();

    // 统计分析
    SystemStatistics computeStatistics() const;

    // 持久化（支持完整薪资字段，UTF-8 编码）
    bool saveToFile(const std::string& filename, std::string* errorMsg = nullptr) const;
    bool loadFromFile(const std::string& filename, std::string* errorMsg = nullptr);

    // 预置演示数据
    void seedSampleData();
};

#endif // EMPLOYEESYSTEM_H
