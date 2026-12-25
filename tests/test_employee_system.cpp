#include "EmployeeSystem.h"
#include "Manager.h"
#include "SalesManager.h"
#include "Salesman.h"
#include "Technician.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int gPassed = 0;
int gFailed = 0;

struct TempFileGuard {
    std::filesystem::path path;
    explicit TempFileGuard(const std::string& utf8Filename)
        : path(std::filesystem::temp_directory_path() / std::filesystem::u8path(utf8Filename)) {}
    ~TempFileGuard() {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }
    std::string utf8() const { return path.u8string(); }
};

void writeRawFile(const TempFileGuard& guard, const std::string& content) {
    std::ofstream out(guard.path, std::ios::binary | std::ios::trunc);
    if (!out) {
        throw std::runtime_error("Failed to create temp test file: " + guard.utf8());
    }
    out << content;
}

void assertTrue(bool cond, const std::string& msg) {
    if (!cond) {
        throw std::runtime_error(msg);
    }
}

void assertNear(double actual, double expected, double eps, const std::string& msg) {
    if (std::fabs(actual - expected) > eps) {
        throw std::runtime_error(msg + " (expected " + std::to_string(expected) +
                                 ", got " + std::to_string(actual) + ")");
    }
}

void runTest(const std::string& name, void (*fn)()) {
    try {
        fn();
        std::cout << "[PASS] " << name << "\n";
        ++gPassed;
    } catch (const std::exception& ex) {
        std::cerr << "[FAIL] " << name << ": " << ex.what() << "\n";
        ++gFailed;
    }
}

void testPolymorphicSalariesAndVirtualInheritance() {
    Manager m(1, "张明远", 'M', "总经办", "P9", 18000.0);
    Technician t(2, "陈思源", 'M', "研发部", "T6", 176.0, 120.0);
    Salesman s(3, "王俊杰", 'M', "华东销售部", "S4", 250000.0, 0.04);
    SalesManager sm(4, "吴振华", 'M', "华东销售部", "M6", 6500.0, 500000.0, 0.006);

    assertNear(m.calculateSalary(), 18000.0, 1e-6, "Manager salary mismatch");
    assertNear(t.calculateSalary(), 21120.0, 1e-6, "Technician salary mismatch");
    assertNear(s.calculateSalary(), 10000.0, 1e-6, "Salesman salary mismatch");
    assertNear(sm.calculateSalary(), 9500.0, 1e-6, "SalesManager salary mismatch");

    // 验证 SalesManager 菱形虚继承下能准确识别为 SalesManager 而非被误判为 Manager
    const Employee& polySm = sm;
    assertTrue(polySm.getRoleType() == EmployeeRole::SalesManager, "SalesManager role type mismatch");
    assertTrue(polySm.getId() == 4, "Virtual base Employee::getId mismatch");
}

void testCrudAndDuplicateIdValidation() {
    EmployeeSystem sys;
    std::string err;

    assertTrue(sys.addEmployee(std::make_unique<Manager>(101, "李华", 'M', "行政部", "P7", 10000.0), &err),
               "First add should succeed");
    assertTrue(!sys.addEmployee(std::make_unique<Technician>(101, "重复ID", 'F', "研发部", "T5", 100.0, 80.0), &err),
               "Duplicate ID should fail");
    assertTrue(!err.empty(), "Duplicate ID should produce error message");

    // 跨岗位编辑（Manager -> Technician）
    assertTrue(sys.updateEmployee(101, std::make_unique<Technician>(101, "李华", 'M', "研发部", "T6", 160.0, 110.0), &err),
               "Cross-role update should succeed");
    const Employee* updated = sys.searchEmployee(101);
    assertTrue(updated != nullptr && updated->getRoleType() == EmployeeRole::Technician,
               "Updated employee should now be Technician");
    assertNear(updated->calculateSalary(), 17600.0, 1e-6, "Updated salary mismatch");

    assertTrue(sys.deleteEmployee(101), "Delete should succeed");
    assertTrue(sys.searchEmployee(101) == nullptr, "Deleted employee should no longer exist");
}

void testInvalidAddAndUpdateInputs() {
    EmployeeSystem sys;
    std::string err;

    assertTrue(!sys.addEmployee(nullptr, &err), "Null employee should fail");
    assertTrue(!sys.addEmployee(std::make_unique<Manager>(0, "零编号", 'M', "总经办", "P7", 8000.0), &err),
               "Non-positive ID should fail");
    assertTrue(!sys.addEmployee(std::make_unique<Manager>(-5, "负编号", 'M', "总经办", "P7", 8000.0), &err),
               "Negative ID should fail");
    assertTrue(!sys.addEmployee(std::make_unique<Manager>(201, "", 'M', "总经办", "P7", 8000.0), &err),
               "Empty name should fail");
    assertTrue(!sys.addEmployee(std::make_unique<Manager>(202, "负薪", 'M', "总经办", "P7", -1.0), &err),
               "Negative salary should fail");
    assertTrue(!sys.addEmployee(std::make_unique<Technician>(203, "负工时", 'M', "研发部", "T5", -10.0, 100.0), &err),
               "Negative work hours should fail");
    assertTrue(!sys.addEmployee(std::make_unique<Salesman>(204, "高提成", 'M', "销售部", "S3", 10000.0, 1.05), &err),
               "Commission rate > 1.0 should fail");
    assertTrue(!sys.addEmployee(std::make_unique<SalesManager>(205, "无穷底薪", 'M', "销售部", "M5",
                                                               std::numeric_limits<double>::infinity(), 0.0, 0.01), &err),
               "Inf base salary should fail");

    assertTrue(sys.addEmployee(std::make_unique<Manager>(301, "张三", 'M', "行政部", "P7", 9000.0), &err),
               "Valid add 301 should succeed");
    assertTrue(sys.addEmployee(std::make_unique<Manager>(302, "李四", 'F', "行政部", "P7", 9500.0), &err),
               "Valid add 302 should succeed");

    assertTrue(!sys.updateEmployee(301, std::make_unique<Manager>(302, "冲突编号", 'M', "行政部", "P7", 9000.0), &err),
               "Updating to existing ID 302 should fail");
    assertTrue(!sys.updateEmployee(301, std::make_unique<Salesman>(301, "超限", 'M', "销售部", "S3", 1000.0, 1.5), &err),
               "Updating with invalid commission rate should fail");
    assertTrue(sys.searchEmployee(301)->getName() == "张三", "Failed update must preserve original record");
}

void testDepartmentSalesAggregationAndRefreshSalesManagers() {
    EmployeeSystem sys;
    sys.addEmployee(std::make_unique<Salesman>(1, "甲", 'M', "华东销售部", "S3", 120000.0, 0.04));
    sys.addEmployee(std::make_unique<Salesman>(2, "乙", 'F', "华东销售部", "S3", 180000.0, 0.04));
    sys.addEmployee(std::make_unique<Salesman>(3, "丙", 'M', "华南销售部", "S3", 90000.0, 0.04));
    sys.addEmployee(std::make_unique<Manager>(4, "丁", 'M', "华东销售部", "P8", 15000.0));
    sys.addEmployee(std::make_unique<SalesManager>(5, "戊", 'M', "华东销售部", "M6", 6000.0, 0.0, 0.01));

    assertNear(sys.computeDepartmentSales("华东销售部"), 300000.0, 1e-6, "East dept sales sum mismatch");
    assertNear(sys.computeDepartmentSales("华南销售部"), 90000.0, 1e-6, "South dept sales sum mismatch");
    assertNear(sys.computeDepartmentSales("研发部"), 0.0, 1e-6, "Empty sales dept should be 0");

    assertTrue(sys.refreshAllSalesManagers() == 1, "Expected 1 SalesManager refreshed");
    const auto* sm = dynamic_cast<const SalesManager*>(sys.searchEmployee(5));
    assertTrue(sm != nullptr, "SalesManager 5 should exist");
    assertNear(sm->getDepartmentSales(), 300000.0, 1e-6, "Refreshed dept sales mismatch");
    assertNear(sm->calculateSalary(), 9000.0, 1e-6, "Refreshed SalesManager salary mismatch");

    // 再次调用应无需更新
    assertTrue(sys.refreshAllSalesManagers() == 0, "Second refresh should report 0 changes");

    // 修改销售员销售额并再次同步
    assertTrue(sys.updateEmployee(1, std::make_unique<Salesman>(1, "甲", 'M', "华东销售部", "S3", 220000.0, 0.04)),
               "Salesman 1 update should succeed");
    assertTrue(sys.refreshAllSalesManagers() == 1, "SalesManager should refresh after salesman update");
    assertNear(sm->getDepartmentSales(), 400000.0, 1e-6, "Updated dept sales mismatch");
}

void testFilterAndSorting() {
    EmployeeSystem sys;
    sys.seedSampleData();

    // 按岗位 + 性别组合筛选
    EmployeeFilter f1;
    f1.role = EmployeeRole::Salesman;
    f1.gender = 'M';
    auto r1 = sys.queryEmployees(f1, SortField::Salary, false);
    assertTrue(r1.size() == 2, "Expected 2 male salesmen in sample data");
    assertTrue(r1[0]->calculateSalary() >= r1[1]->calculateSalary(), "Descending salary sort failed");

    // 关键词匹配部门
    EmployeeFilter f2;
    f2.keyword = "研发部";
    auto r2 = sys.queryEmployees(f2, SortField::Id, true);
    assertTrue(r2.size() == 2, "Expected 2 employees in R&D dept");
    assertTrue(r2[0]->getId() < r2[1]->getId(), "Ascending ID sort failed");
}

void testChineseLocaleSorting() {
#ifdef _WIN32
    EmployeeSystem sys;
    sys.addEmployee(std::make_unique<Manager>(1, "周雨桐", 'F', "部门A", "P1", 8000.0));
    sys.addEmployee(std::make_unique<Manager>(2, "张明远", 'M', "部门A", "P1", 8000.0));
    sys.addEmployee(std::make_unique<Manager>(3, "陈思源", 'M', "部门A", "P1", 8000.0));
    sys.addEmployee(std::make_unique<Manager>(4, "王俊杰", 'M', "部门A", "P1", 8000.0));
    sys.addEmployee(std::make_unique<Manager>(5, "林婉清", 'F', "部门A", "P1", 8000.0));

    auto sorted = sys.queryEmployees(EmployeeFilter{}, SortField::Name, true);
    assertTrue(sorted.size() == 5, "Expected 5 employees");
    std::vector<std::string> actualOrder;
    for (const Employee* e : sorted) {
        actualOrder.push_back(e->getName());
    }
    const std::vector<std::string> expectedOrder = {"陈思源", "林婉清", "王俊杰", "张明远", "周雨桐"};
    assertTrue(actualOrder == expectedOrder, "Chinese pinyin/locale name sort order mismatch");
#endif
}

void testStatisticsComputationAndEmpty() {
    EmployeeSystem emptySys;
    SystemStatistics emptyStats = emptySys.computeStatistics();
    assertTrue(emptyStats.totalCount == 0, "Empty totalCount should be 0");
    assertTrue(emptyStats.maleCount == 0 && emptyStats.femaleCount == 0, "Empty gender counts should be 0");
    assertNear(emptyStats.totalSalary, 0.0, 1e-9, "Empty totalSalary should be 0");
    assertNear(emptyStats.averageSalary, 0.0, 1e-9, "Empty averageSalary should be 0");
    assertTrue(emptyStats.departmentStats.empty(), "Empty departmentStats should be empty");

    EmployeeSystem sys;
    sys.seedSampleData();

    SystemStatistics stats = sys.computeStatistics();
    assertTrue(stats.totalCount == 8, "Expected 8 sample employees");
    assertTrue(stats.maleCount == 5 && stats.femaleCount == 3, "Gender counts mismatch");
    assertTrue(stats.roleStats[static_cast<int>(EmployeeRole::Manager)].count == 2, "Manager count mismatch");
    assertTrue(stats.roleStats[static_cast<int>(EmployeeRole::Technician)].count == 2, "Technician count mismatch");
    assertTrue(stats.roleStats[static_cast<int>(EmployeeRole::Salesman)].count == 3, "Salesman count mismatch");
    assertTrue(stats.roleStats[static_cast<int>(EmployeeRole::SalesManager)].count == 1, "SalesManager count mismatch");
    assertTrue(stats.maxSalary >= stats.averageSalary && stats.averageSalary >= stats.minSalary,
               "Salary ordering invariant broken");
    assertTrue(stats.departmentStats.size() == 5, "Expected 5 unique departments in sample data");
}

void testGenderNormalization() {
    Manager m(1, "测试", 'f', "行政部", "P6", 8000.0);
    assertTrue(m.getGender() == 'F', "Constructor should normalize 'f' to 'F'");
    m.setGender('m');
    assertTrue(m.getGender() == 'M', "setGender('m') should normalize to 'M'");
    m.setGender('f');
    assertTrue(m.getGender() == 'F', "setGender('f') should normalize to 'F'");
    m.setGender('X');
    assertTrue(m.getGender() == 'M', "setGender('X') should fallback to 'M'");
}

void testFilePersistenceRoundTripAndPrecision() {
    EmployeeSystem sys;
    sys.seedSampleData();
    // 5 位小数提成比例：1,000,000 * 0.04125 = 41,250.00
    assertTrue(sys.addEmployee(std::make_unique<Salesman>(2001, "高精度销售", 'F', "华北销售部", "S5", 1000000.0, 0.04125)),
               "Add precision Salesman 2001 should succeed");
    // 5 位小数部门提成比例：500,000 * 0.00525 + 6000 = 8,625.00
    assertTrue(sys.addEmployee(std::make_unique<SalesManager>(2002, "高精度总监", 'M', "华北销售部", "M6", 6000.0, 500000.0, 0.00525)),
               "Add precision SalesManager 2002 should succeed");

    TempFileGuard guard("staffpay_roundtrip_员工数据.dat");
    std::string err;
    assertTrue(sys.saveToFile(guard.utf8(), &err), "saveToFile failed: " + err);

    EmployeeSystem loaded;
    assertTrue(loaded.loadFromFile(guard.utf8(), &err), "loadFromFile failed: " + err);

    auto origAll = sys.getAllEmployees();
    auto loadAll = loaded.getAllEmployees();
    assertTrue(origAll.size() == loadAll.size(), "Loaded count mismatch");

    for (size_t i = 0; i < origAll.size(); ++i) {
        assertTrue(origAll[i]->getId() == loadAll[i]->getId(), "ID mismatch after reload");
        assertTrue(origAll[i]->getName() == loadAll[i]->getName(), "Name mismatch after reload");
        assertTrue(origAll[i]->getRoleType() == loadAll[i]->getRoleType(), "Role mismatch after reload");
        assertTrue(origAll[i]->getDepartment() == loadAll[i]->getDepartment(), "Dept mismatch after reload");
        assertNear(origAll[i]->calculateSalary(), loadAll[i]->calculateSalary(), 1e-6, "Salary mismatch after reload");
    }

    const auto* smLoaded = dynamic_cast<const Salesman*>(loaded.searchEmployee(2001));
    assertTrue(smLoaded != nullptr, "Precision Salesman 2001 missing");
    assertNear(smLoaded->getCommissionRate(), 0.04125, 1e-8, "Salesman commission precision lost");
    assertNear(smLoaded->calculateSalary(), 41250.0, 1e-4, "Salesman precision salary drifted");

    const auto* mgrLoaded = dynamic_cast<const SalesManager*>(loaded.searchEmployee(2002));
    assertTrue(mgrLoaded != nullptr, "Precision SalesManager 2002 missing");
    assertNear(mgrLoaded->getDeptCommissionRate(), 0.00525, 1e-8, "SalesManager dept commission precision lost");
    assertNear(mgrLoaded->calculateSalary(), 8625.0, 1e-4, "SalesManager precision salary drifted");
}

void testLoadFromFileRejectsCorruptAndPreservesExisting() {
    EmployeeSystem sys;
    sys.addEmployee(std::make_unique<Manager>(9001, "保留员工", 'M', "总经办", "P9", 20000.0));

    auto expectLoadFail = [&sys](const std::string& filename, const std::string& content, const std::string& caseName) {
        TempFileGuard guard(filename);
        writeRawFile(guard, content);
        std::string err;
        bool ok = sys.loadFromFile(guard.utf8(), &err);
        assertTrue(!ok, caseName + ": expected loadFromFile to fail");
        assertTrue(!err.empty(), caseName + ": expected error message");
        assertTrue(sys.getAllEmployees().size() == 1 && sys.searchEmployee(9001) != nullptr,
                   caseName + ": failed load must preserve existing employees");
    };

    expectLoadFail("staffpay_bad_neg_id.dat",
                   "CM_DATA_V2\nManager\t-5\t张三\tM\t总经办\tP7\t8000\t0\t0\n",
                   "Negative ID");
    expectLoadFail("staffpay_bad_trailing.dat",
                   "CM_DATA_V2\nManager\t1001abc\t张三\tM\t总经办\tP7\t8000\t0\t0\n",
                   "Trailing non-digit ID");
    expectLoadFail("staffpay_bad_empty_name.dat",
                   "CM_DATA_V2\nManager\t1001\t   \tM\t总经办\tP7\t8000\t0\t0\n",
                   "Empty name");
    expectLoadFail("staffpay_bad_dup_id.dat",
                   "CM_DATA_V2\nManager\t1001\t甲\tM\t总经办\tP7\t8000\t0\t0\nManager\t1001\t乙\tF\t行政部\tP7\t9000\t0\t0\n",
                   "Duplicate ID");
    expectLoadFail("staffpay_bad_inf.dat",
                   "CM_DATA_V2\nManager\t1001\t甲\tM\t总经办\tP7\tinf\t0\t0\n",
                   "Inf salary");
    expectLoadFail("staffpay_bad_nan.dat",
                   "CM_DATA_V2\nTechnician\t1001\t甲\tM\t研发部\tT5\tnan\t100\t0\n",
                   "NaN hours");
    expectLoadFail("staffpay_bad_gender.dat",
                   "CM_DATA_V2\nManager\t1001\t甲\tX\t总经办\tP7\t8000\t0\t0\n",
                   "Invalid gender token");
    expectLoadFail("staffpay_bad_rate.dat",
                   "CM_DATA_V2\nSalesman\t1001\t甲\tM\t销售部\tS3\t10000\t1.2\t0\n",
                   "Commission rate > 1.0");
    expectLoadFail("staffpay_bad_legacy0.dat",
                   "0\n",
                   "Legacy header 0");
    expectLoadFail("staffpay_bad_legacy_neg.dat",
                   "-1\n",
                   "Legacy header -1");
}

void testSampleDataFileLoadsCleanly() {
    std::filesystem::path samplePath = std::filesystem::u8path("samples/demo_employees.dat");
    if (!std::filesystem::exists(samplePath)) {
        samplePath = std::filesystem::u8path("../samples/demo_employees.dat");
    }
    assertTrue(std::filesystem::exists(samplePath), "samples/demo_employees.dat not found");

    EmployeeSystem sys;
    std::string err;
    assertTrue(sys.loadFromFile(samplePath.u8string(), &err), "Failed to load demo_employees.dat: " + err);
    assertTrue(sys.getAllEmployees().size() == 8, "Expected 8 employees in demo_employees.dat");
    const auto* s1005 = dynamic_cast<const Salesman*>(sys.searchEmployee(1005));
    assertTrue(s1005 != nullptr, "Expected Salesman 1005 in demo_employees.dat");
    assertNear(s1005->getCommissionRate(), 0.04125, 1e-8, "Expected 0.04125 commission rate in demo_employees.dat");
}

} // namespace

int main() {
    runTest("Polymorphic salaries & virtual inheritance", testPolymorphicSalariesAndVirtualInheritance);
    runTest("CRUD & duplicate ID validation", testCrudAndDuplicateIdValidation);
    runTest("Invalid add & update inputs", testInvalidAddAndUpdateInputs);
    runTest("Department sales aggregation & refreshAllSalesManagers", testDepartmentSalesAggregationAndRefreshSalesManagers);
    runTest("Multi-criteria filter & sorting", testFilterAndSorting);
    runTest("Chinese locale sorting", testChineseLocaleSorting);
    runTest("Statistics computation & empty state", testStatisticsComputationAndEmpty);
    runTest("Gender normalization", testGenderNormalization);
    runTest("UTF-8 file persistence round-trip & precision", testFilePersistenceRoundTripAndPrecision);
    runTest("Malformed & legacy-0 file rejection", testLoadFromFileRejectsCorruptAndPreservesExisting);
    runTest("Sample demo_employees.dat loading", testSampleDataFileLoadsCleanly);

    std::cout << "\nSummary: " << gPassed << " passed, " << gFailed << " failed.\n";
    return gFailed == 0 ? 0 : 1;
}
