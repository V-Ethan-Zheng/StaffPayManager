#include "EmployeeSystem.h"

#include "Manager.h"
#include "SalesManager.h"
#include "Salesman.h"
#include "Technician.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include <set>
#include <sstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {

std::string toLowerAscii(std::string s) {
    for (char& ch : s) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return s;
}

bool containsCaseInsensitive(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) {
        return true;
    }
    return toLowerAscii(haystack).find(toLowerAscii(needle)) != std::string::npos;
}

std::string sanitizeField(std::string s) {
    for (char& ch : s) {
        if (ch == '\t' || ch == '\r' || ch == '\n') {
            ch = ' ';
        }
    }
    return s;
}

std::vector<std::string> splitByTab(const std::string& line) {
    std::vector<std::string> parts;
    std::string current;
    for (char ch : line) {
        if (ch == '\t') {
            parts.push_back(current);
            current.clear();
        } else if (ch != '\r') {
            current.push_back(ch);
        }
    }
    parts.push_back(current);
    return parts;
}

std::string trimSpaces(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r')) {
        --end;
    }
    return s.substr(start, end - start);
}

bool parseIntStrict(const std::string& raw, int& outVal) {
    std::string s = trimSpaces(raw);
    if (s.empty()) {
        return false;
    }
    try {
        size_t pos = 0;
        long long v = std::stoll(s, &pos, 10);
        if (pos != s.size()) {
            return false;
        }
        if (v < std::numeric_limits<int>::min() || v > std::numeric_limits<int>::max()) {
            return false;
        }
        outVal = static_cast<int>(v);
        return true;
    } catch (...) {
        return false;
    }
}

bool parseDoubleStrict(const std::string& raw, double& outVal) {
    std::string s = trimSpaces(raw);
    if (s.empty()) {
        return false;
    }
    try {
        size_t pos = 0;
        double v = std::stod(s, &pos);
        if (pos != s.size() || !std::isfinite(v)) {
            return false;
        }
        outVal = v;
        return true;
    } catch (...) {
        return false;
    }
}

bool parseGenderToken(const std::string& raw, char& outGender) {
    std::string s = trimSpaces(raw);
    if (s == "M" || s == "m") {
        outGender = 'M';
        return true;
    }
    if (s == "F" || s == "f") {
        outGender = 'F';
        return true;
    }
    return false;
}

bool validateEmployeeParams(const Employee& emp, std::string* errorMsg) {
    if (emp.getId() <= 0) {
        if (errorMsg) *errorMsg = "员工编号必须为正整数。";
        return false;
    }
    if (emp.getName().empty()) {
        if (errorMsg) *errorMsg = "员工姓名不能为空。";
        return false;
    }
    switch (emp.getRoleType()) {
        case EmployeeRole::Manager: {
            const auto* m = dynamic_cast<const Manager*>(&emp);
            if (!m || !std::isfinite(m->getFixedMonthlySalary()) || m->getFixedMonthlySalary() < 0.0) {
                if (errorMsg) *errorMsg = "经理固定月薪必须为非负有限数值。";
                return false;
            }
            break;
        }
        case EmployeeRole::Technician: {
            const auto* t = dynamic_cast<const Technician*>(&emp);
            if (!t || !std::isfinite(t->getWorkHours()) || t->getWorkHours() < 0.0 ||
                !std::isfinite(t->getHourlyRate()) || t->getHourlyRate() < 0.0) {
                if (errorMsg) *errorMsg = "技术人员工时与时薪必须为非负有限数值。";
                return false;
            }
            break;
        }
        case EmployeeRole::Salesman: {
            const auto* s = dynamic_cast<const Salesman*>(&emp);
            if (!s || !std::isfinite(s->getSalesAmount()) || s->getSalesAmount() < 0.0 ||
                !std::isfinite(s->getCommissionRate()) || s->getCommissionRate() < 0.0 ||
                s->getCommissionRate() > 1.0) {
                if (errorMsg) *errorMsg = "销售人员销售额必须非负，提成比例应在 0.0 ~ 1.0 之间。";
                return false;
            }
            break;
        }
        case EmployeeRole::SalesManager: {
            const auto* sm = dynamic_cast<const SalesManager*>(&emp);
            if (!sm || !std::isfinite(sm->getBaseSalary()) || sm->getBaseSalary() < 0.0 ||
                !std::isfinite(sm->getDepartmentSales()) || sm->getDepartmentSales() < 0.0 ||
                !std::isfinite(sm->getDeptCommissionRate()) || sm->getDeptCommissionRate() < 0.0 ||
                sm->getDeptCommissionRate() > 1.0) {
                if (errorMsg) *errorMsg = "销售经理底薪与部门销售额必须非负，部门提成比例应在 0.0 ~ 1.0 之间。";
                return false;
            }
            break;
        }
    }
    return true;
}

#ifdef _WIN32
std::wstring utf8ToWideCore(const std::string& utf8) {
    if (utf8.empty()) {
        return L"";
    }
    int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (sizeNeeded <= 0) {
        return L"";
    }
    std::wstring result(static_cast<size_t>(sizeNeeded), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), result.data(), sizeNeeded);
    return result;
}

int compareStringsLocale(const std::string& a, const std::string& b) {
    if (a == b) {
        return 0;
    }
    std::wstring wa = utf8ToWideCore(a);
    std::wstring wb = utf8ToWideCore(b);
    int res = CompareStringEx(
        L"zh-CN",
        SORT_DIGITSASNUMBERS,
        wa.data(), static_cast<int>(wa.size()),
        wb.data(), static_cast<int>(wb.size()),
        nullptr, nullptr, 0);
    if (res == 0) {
        res = CompareStringW(
            LOCALE_USER_DEFAULT,
            SORT_DIGITSASNUMBERS,
            wa.data(), static_cast<int>(wa.size()),
            wb.data(), static_cast<int>(wb.size()));
    }
    if (res == CSTR_LESS_THAN) return -1;
    if (res == CSTR_GREATER_THAN) return 1;
    if (res == CSTR_EQUAL) return 0;
    return a.compare(b);
}
#else
int compareStringsLocale(const std::string& a, const std::string& b) {
    return a.compare(b);
}
#endif

} // namespace

bool EmployeeSystem::addEmployee(std::unique_ptr<Employee> emp, std::string* errorMsg) {
    if (!emp) {
        if (errorMsg) *errorMsg = "员工对象为空。";
        return false;
    }
    if (!validateEmployeeParams(*emp, errorMsg)) {
        return false;
    }
    if (searchEmployee(emp->getId()) != nullptr) {
        if (errorMsg) *errorMsg = "编号 " + std::to_string(emp->getId()) + " 已存在，无法重复添加。";
        return false;
    }
    employees_.push_back(std::move(emp));
    return true;
}

bool EmployeeSystem::updateEmployee(int originalId,
                                    std::unique_ptr<Employee> updated,
                                    std::string* errorMsg) {
    if (!updated) {
        if (errorMsg) *errorMsg = "更新的员工对象为空。";
        return false;
    }
    if (!validateEmployeeParams(*updated, errorMsg)) {
        return false;
    }

    auto targetIt = std::find_if(employees_.begin(), employees_.end(),
                                 [originalId](const std::unique_ptr<Employee>& e) {
                                     return e->getId() == originalId;
                                 });
    if (targetIt == employees_.end()) {
        if (errorMsg) *errorMsg = "未找到编号为 " + std::to_string(originalId) + " 的员工。";
        return false;
    }

    if (updated->getId() != originalId && searchEmployee(updated->getId()) != nullptr) {
        if (errorMsg) *errorMsg = "新编号 " + std::to_string(updated->getId()) + " 已被其他员工占用。";
        return false;
    }

    *targetIt = std::move(updated);
    return true;
}

bool EmployeeSystem::deleteEmployee(int id) {
    auto it = std::remove_if(employees_.begin(), employees_.end(),
                             [id](const std::unique_ptr<Employee>& e) {
                                 return e->getId() == id;
                             });
    if (it == employees_.end()) {
        return false;
    }
    employees_.erase(it, employees_.end());
    return true;
}

void EmployeeSystem::clear() {
    employees_.clear();
}

Employee* EmployeeSystem::searchEmployee(int id) {
    for (auto& e : employees_) {
        if (e->getId() == id) {
            return e.get();
        }
    }
    return nullptr;
}

const Employee* EmployeeSystem::searchEmployee(int id) const {
    for (const auto& e : employees_) {
        if (e->getId() == id) {
            return e.get();
        }
    }
    return nullptr;
}

const Employee* EmployeeSystem::searchEmployee(const std::string& name) const {
    for (const auto& e : employees_) {
        if (e->getName() == name) {
            return e.get();
        }
    }
    return nullptr;
}

std::vector<const Employee*> EmployeeSystem::getAllEmployees() const {
    std::vector<const Employee*> result;
    result.reserve(employees_.size());
    for (const auto& e : employees_) {
        result.push_back(e.get());
    }
    return result;
}

std::vector<const Employee*> EmployeeSystem::queryEmployees(const EmployeeFilter& filter,
                                                            SortField sortField,
                                                            bool ascending) const {
    std::vector<const Employee*> result;
    for (const auto& ptr : employees_) {
        const Employee* e = ptr.get();
        if (filter.role.has_value() && e->getRoleType() != filter.role.value()) {
            continue;
        }
        if (filter.gender.has_value() && e->getGender() != filter.gender.value()) {
            continue;
        }
        if (!filter.department.empty() && e->getDepartment() != filter.department) {
            continue;
        }
        if (!filter.keyword.empty()) {
            const std::string idStr = std::to_string(e->getId());
            const bool matched = containsCaseInsensitive(idStr, filter.keyword)
                              || containsCaseInsensitive(e->getName(), filter.keyword)
                              || containsCaseInsensitive(e->getDepartment(), filter.keyword)
                              || containsCaseInsensitive(e->getLevel(), filter.keyword)
                              || containsCaseInsensitive(e->getRoleName(), filter.keyword);
            if (!matched) {
                continue;
            }
        }
        result.push_back(e);
    }

    auto cmp = [sortField, ascending](const Employee* a, const Employee* b) {
        int diff = 0;
        switch (sortField) {
            case SortField::Id:
                diff = (a->getId() < b->getId()) ? -1 : (a->getId() > b->getId() ? 1 : 0);
                break;
            case SortField::Name:
                diff = compareStringsLocale(a->getName(), b->getName());
                break;
            case SortField::Gender:
                diff = (a->getGender() < b->getGender()) ? -1 : (a->getGender() > b->getGender() ? 1 : 0);
                break;
            case SortField::Role: {
                int ra = static_cast<int>(a->getRoleType());
                int rb = static_cast<int>(b->getRoleType());
                diff = (ra < rb) ? -1 : (ra > rb ? 1 : 0);
                break;
            }
            case SortField::Department:
                diff = compareStringsLocale(a->getDepartment(), b->getDepartment());
                break;
            case SortField::Level:
                diff = compareStringsLocale(a->getLevel(), b->getLevel());
                break;
            case SortField::Salary: {
                double sa = a->calculateSalary();
                double sb = b->calculateSalary();
                diff = (sa < sb) ? -1 : (sa > sb ? 1 : 0);
                break;
            }
        }
        if (diff == 0) {
            diff = (a->getId() < b->getId()) ? -1 : (a->getId() > b->getId() ? 1 : 0);
        }
        return ascending ? (diff < 0) : (diff > 0);
    };

    std::sort(result.begin(), result.end(), cmp);
    return result;
}

std::vector<std::string> EmployeeSystem::getUniqueDepartments() const {
    std::set<std::string> depts;
    for (const auto& e : employees_) {
        if (!e->getDepartment().empty()) {
            depts.insert(e->getDepartment());
        }
    }
    return std::vector<std::string>(depts.begin(), depts.end());
}

int EmployeeSystem::getNextAvailableId() const {
    int maxId = 1000;
    for (const auto& e : employees_) {
        if (e->getId() > maxId) {
            maxId = e->getId();
        }
    }
    return maxId + 1;
}

double EmployeeSystem::computeDepartmentSales(const std::string& department) const {
    double total = 0.0;
    for (const auto& e : employees_) {
        if (e->getRoleType() == EmployeeRole::Salesman && e->getDepartment() == department) {
            const auto* salesman = dynamic_cast<const Salesman*>(e.get());
            if (salesman) {
                total += salesman->getSalesAmount();
            }
        }
    }
    return total;
}

int EmployeeSystem::refreshAllSalesManagers() {
    int updatedCount = 0;
    for (auto& e : employees_) {
        if (e->getRoleType() == EmployeeRole::SalesManager) {
            auto* sm = dynamic_cast<SalesManager*>(e.get());
            if (sm) {
                const double newSales = computeDepartmentSales(sm->getDepartment());
                if (std::fabs(sm->getDepartmentSales() - newSales) > 1e-9) {
                    sm->setDepartmentSales(newSales);
                    ++updatedCount;
                }
            }
        }
    }
    return updatedCount;
}

SystemStatistics EmployeeSystem::computeStatistics() const {
    SystemStatistics stats;
    for (int i = 0; i < 4; ++i) {
        stats.roleStats[i].role = static_cast<EmployeeRole>(i);
    }
    if (employees_.empty()) {
        return stats;
    }

    stats.minSalary = std::numeric_limits<double>::max();
    stats.maxSalary = std::numeric_limits<double>::lowest();
    std::map<std::string, DepartmentStat> deptMap;

    for (const auto& ptr : employees_) {
        const Employee* e = ptr.get();
        const double salary = e->calculateSalary();
        stats.totalCount++;
        stats.totalSalary += salary;

        if (e->getGender() == 'M') {
            stats.maleCount++;
        } else {
            stats.femaleCount++;
        }

        const int roleIdx = static_cast<int>(e->getRoleType());
        stats.roleStats[roleIdx].count++;
        stats.roleStats[roleIdx].totalSalary += salary;

        if (salary > stats.maxSalary) {
            stats.maxSalary = salary;
            stats.maxSalaryEmployee = e->getName() + " (ID:" + std::to_string(e->getId()) + ")";
        }
        if (salary < stats.minSalary) {
            stats.minSalary = salary;
            stats.minSalaryEmployee = e->getName() + " (ID:" + std::to_string(e->getId()) + ")";
        }

        const std::string deptKey = e->getDepartment().empty() ? "未分配部门" : e->getDepartment();
        auto& d = deptMap[deptKey];
        d.department = deptKey;
        d.count++;
        d.totalSalary += salary;
    }

    stats.averageSalary = stats.totalSalary / stats.totalCount;
    for (auto& kv : deptMap) {
        stats.departmentStats.push_back(std::move(kv.second));
    }
    std::sort(stats.departmentStats.begin(), stats.departmentStats.end(),
              [](const DepartmentStat& a, const DepartmentStat& b) {
                  return a.totalSalary > b.totalSalary;
              });
    return stats;
}

bool EmployeeSystem::saveToFile(const std::string& filename, std::string* errorMsg) const {
    std::ofstream outfile(std::filesystem::u8path(filename), std::ios::binary | std::ios::trunc);
    if (!outfile) {
        if (errorMsg) *errorMsg = "无法打开文件进行写入：" + filename;
        return false;
    }

    outfile << "CM_DATA_V2\n";
    outfile << std::fixed << std::setprecision(8);

    for (const auto& ptr : employees_) {
        const Employee* e = ptr.get();
        double p1 = 0.0;
        double p2 = 0.0;
        double p3 = 0.0;
        switch (e->getRoleType()) {
            case EmployeeRole::Manager: {
                const auto* m = dynamic_cast<const Manager*>(e);
                p1 = m ? m->getFixedMonthlySalary() : Manager::kDefaultFixedSalary;
                break;
            }
            case EmployeeRole::Technician: {
                const auto* t = dynamic_cast<const Technician*>(e);
                p1 = t ? t->getWorkHours() : Technician::kDefaultWorkHours;
                p2 = t ? t->getHourlyRate() : Technician::kDefaultHourlyRate;
                break;
            }
            case EmployeeRole::Salesman: {
                const auto* s = dynamic_cast<const Salesman*>(e);
                p1 = s ? s->getSalesAmount() : 0.0;
                p2 = s ? s->getCommissionRate() : Salesman::kDefaultCommissionRate;
                break;
            }
            case EmployeeRole::SalesManager: {
                const auto* sm = dynamic_cast<const SalesManager*>(e);
                p1 = sm ? sm->getBaseSalary() : SalesManager::kDefaultBaseSalary;
                p2 = sm ? sm->getDepartmentSales() : 0.0;
                p3 = sm ? sm->getDeptCommissionRate() : SalesManager::kDefaultDeptCommissionRate;
                break;
            }
        }

        outfile << roleToCode(e->getRoleType()) << '\t'
                << e->getId() << '\t'
                << sanitizeField(e->getName()) << '\t'
                << e->getGender() << '\t'
                << sanitizeField(e->getDepartment()) << '\t'
                << sanitizeField(e->getLevel()) << '\t'
                << p1 << '\t' << p2 << '\t' << p3 << '\n';
    }

    if (!outfile.good()) {
        if (errorMsg) *errorMsg = "写入文件时发生 I/O 错误。";
        return false;
    }
    return true;
}

bool EmployeeSystem::loadFromFile(const std::string& filename, std::string* errorMsg) {
    std::ifstream infile(std::filesystem::u8path(filename), std::ios::binary);
    if (!infile) {
        if (errorMsg) *errorMsg = "无法打开文件进行读取：" + filename;
        return false;
    }

    std::string header;
    if (!std::getline(infile, header)) {
        if (errorMsg) *errorMsg = "文件为空。";
        return false;
    }
    if (!header.empty() && header.back() == '\r') {
        header.pop_back();
    }

    std::vector<std::unique_ptr<Employee>> loaded;
    std::set<int> seenIds;
    if (header == "CM_DATA_V2") {
        std::string line;
        int lineNo = 1;
        while (std::getline(infile, line)) {
            ++lineNo;
            if (line.empty() || line == "\r") {
                continue;
            }
            auto cols = splitByTab(line);
            if (cols.size() < 9) {
                if (errorMsg) *errorMsg = "第 " + std::to_string(lineNo) + " 行字段数量不足。";
                return false;
            }
            EmployeeRole role{};
            if (!roleFromCode(trimSpaces(cols[0]), role)) {
                if (errorMsg) *errorMsg = "第 " + std::to_string(lineNo) + " 行包含未知员工类型：" + cols[0];
                return false;
            }

            int id = 0;
            if (!parseIntStrict(cols[1], id) || id <= 0) {
                if (errorMsg) *errorMsg = "第 " + std::to_string(lineNo) + " 行员工编号非法：" + cols[1];
                return false;
            }
            if (!seenIds.insert(id).second) {
                if (errorMsg) *errorMsg = "第 " + std::to_string(lineNo) + " 行存在重复的员工编号：" + std::to_string(id);
                return false;
            }

            std::string name = trimSpaces(cols[2]);
            if (name.empty()) {
                if (errorMsg) *errorMsg = "第 " + std::to_string(lineNo) + " 行员工姓名为空。";
                return false;
            }

            char gender = 'M';
            if (!parseGenderToken(cols[3], gender)) {
                if (errorMsg) *errorMsg = "第 " + std::to_string(lineNo) + " 行性别标识非法：" + cols[3];
                return false;
            }

            std::string dept = cols[4];
            std::string level = cols[5];
            double p1 = 0.0;
            double p2 = 0.0;
            double p3 = 0.0;
            if (!parseDoubleStrict(cols[6], p1) || !parseDoubleStrict(cols[7], p2) || !parseDoubleStrict(cols[8], p3)) {
                if (errorMsg) *errorMsg = "第 " + std::to_string(lineNo) + " 行薪资数值格式非法或包含 NaN/Inf。";
                return false;
            }
            if (p1 < 0.0 || p2 < 0.0 || p3 < 0.0) {
                if (errorMsg) *errorMsg = "第 " + std::to_string(lineNo) + " 行薪资参数不能为负数。";
                return false;
            }

            std::unique_ptr<Employee> emp;
            switch (role) {
                case EmployeeRole::Manager:
                    emp = std::make_unique<Manager>(id, name, gender, dept, level, p1);
                    break;
                case EmployeeRole::Technician:
                    emp = std::make_unique<Technician>(id, name, gender, dept, level, p1, p2);
                    break;
                case EmployeeRole::Salesman:
                    emp = std::make_unique<Salesman>(id, name, gender, dept, level, p1, p2);
                    break;
                case EmployeeRole::SalesManager:
                    emp = std::make_unique<SalesManager>(id, name, gender, dept, level, p1, p2, p3);
                    break;
            }
            std::string paramErr;
            if (!validateEmployeeParams(*emp, &paramErr)) {
                if (errorMsg) *errorMsg = "第 " + std::to_string(lineNo) + " 行校验失败：" + paramErr;
                return false;
            }
            loaded.push_back(std::move(emp));
        }
    } else {
        // 兼容旧版多行格式
        int count = 0;
        if (!parseIntStrict(header, count) || count <= 0) {
            if (errorMsg) *errorMsg = "文件头格式无法识别或记录数无效。";
            return false;
        }
        for (int i = 0; i < count; ++i) {
            std::string type, idStr, name, genderStr, dept, level;
            if (!std::getline(infile, type) || !std::getline(infile, idStr) ||
                !std::getline(infile, name) || !std::getline(infile, genderStr) ||
                !std::getline(infile, dept) || !std::getline(infile, level)) {
                if (errorMsg) *errorMsg = "旧版数据文件格式不完整。";
                return false;
            }
            auto stripCr = [](std::string& s) {
                if (!s.empty() && s.back() == '\r') s.pop_back();
            };
            stripCr(type); stripCr(idStr); stripCr(name);
            stripCr(genderStr); stripCr(dept); stripCr(level);

            EmployeeRole role{};
            if (!roleFromCode(trimSpaces(type), role)) {
                if (errorMsg) *errorMsg = "旧版数据文件包含未知员工类型：" + type;
                return false;
            }
            int id = 0;
            if (!parseIntStrict(idStr, id) || id <= 0) {
                if (errorMsg) *errorMsg = "旧版数据文件包含非法员工编号：" + idStr;
                return false;
            }
            if (!seenIds.insert(id).second) {
                if (errorMsg) *errorMsg = "旧版数据文件包含重复员工编号：" + std::to_string(id);
                return false;
            }
            std::string cleanName = trimSpaces(name);
            if (cleanName.empty()) {
                if (errorMsg) *errorMsg = "旧版数据文件包含空姓名记录。";
                return false;
            }
            char gender = 'M';
            if (!parseGenderToken(genderStr, gender)) {
                if (errorMsg) *errorMsg = "旧版数据文件包含非法性别标识：" + genderStr;
                return false;
            }
            switch (role) {
                case EmployeeRole::Manager:
                    loaded.push_back(std::make_unique<Manager>(id, cleanName, gender, dept, level));
                    break;
                case EmployeeRole::Technician:
                    loaded.push_back(std::make_unique<Technician>(id, cleanName, gender, dept, level));
                    break;
                case EmployeeRole::Salesman:
                    loaded.push_back(std::make_unique<Salesman>(id, cleanName, gender, dept, level));
                    break;
                case EmployeeRole::SalesManager:
                    loaded.push_back(std::make_unique<SalesManager>(id, cleanName, gender, dept, level));
                    break;
            }
        }
    }

    employees_ = std::move(loaded);
    return true;
}

void EmployeeSystem::seedSampleData() {
    clear();
    addEmployee(std::make_unique<Manager>(1001, "张明远", 'M', "总经办", "P9 总经理", 18000.0));
    addEmployee(std::make_unique<Manager>(1002, "林婉清", 'F', "行政部", "P7 部门经理", 11500.0));
    addEmployee(std::make_unique<Technician>(1003, "陈思源", 'M', "研发部", "T6 高级工程师", 176.0, 120.0));
    addEmployee(std::make_unique<Technician>(1004, "周雨桐", 'F', "研发部", "T5 算法工程师", 168.0, 110.0));
    addEmployee(std::make_unique<Salesman>(1005, "王俊杰", 'M', "华东销售部", "S4 资深顾问", 285000.0, 0.04));
    addEmployee(std::make_unique<Salesman>(1006, "赵欣怡", 'F', "华东销售部", "S3 客户经理", 215000.0, 0.04));
    addEmployee(std::make_unique<Salesman>(1007, "刘浩然", 'M', "华南销售部", "S3 客户经理", 190000.0, 0.045));
    const double eastSales = computeDepartmentSales("华东销售部");
    addEmployee(std::make_unique<SalesManager>(1008, "吴振华", 'M', "华东销售部", "M6 销售总监", 6500.0, eastSales, 0.006));
}
