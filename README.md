# StaffPayManager — 公司员工信息与薪资管理系统 (v2.0)

基于 **纯 C++17 + Windows 原生 Win32 GUI** 实现的公司员工信息与薪资管理系统。**桌面界面部分仅支持 Windows（原生 Win32 GUI，不依赖 Qt 或其他第三方界面库）**，核心业务逻辑层（`src/core/`）与单元测试（`tests/`）采用纯标准 C++17 编写，可跨平台编译测试；在 Windows 下配合 MinGW `g++` 与 `windres` 即可直接编译为独立的桌面可执行文件（`EmployeeSystemGUI.exe`）。

---

## 一、核心功能特性

1. **完整的 C++ 面向对象类层次（含菱形虚继承）**
   - `Employee`（抽象基类）：封装编号、姓名、性别、部门、级别及多态薪资接口。
   - `Manager`（经理，虚继承 `Employee`）：按固定月薪计薪（默认 ¥8000.00）。
   - `Technician`（技术人员，虚继承 `Employee`）：按月工时 × 时薪计薪（默认 160h × ¥100.00/h）。
   - `Salesman`（销售人员，虚继承 `Employee`）：按当月销售额 × 提成比例计薪（默认 4.00%）。
   - `SalesManager`（销售经理，继承 `Manager` 与 `Salesman`）：按固定底薪 + 所属部门总销售额 × 部门提成比例计薪（默认 ¥5000.00 + 部门业绩 × 0.50%），支持在编辑弹窗中汇总本部门销售员业绩，并支持通过菜单 **员工管理 -> 同步所有销售经理部门业绩** 一键同步所有销售经理业绩。
2. **现代 Windows 原生桌面 GUI（ComCtl32 v6 + Unicode）**
   - **报表表格**：展示全部字段及薪资构成明细，支持整行选中、网格线、双缓冲防闪烁、**点击列头升降序排序（中文按本地汉语习惯排序，带 ▲/▼ 标识）**、**双击行快速编辑**。
   - **实时搜索与多维筛选**：关键词实时模糊匹配（编号/姓名/部门/级别/岗位），支持叠加岗位、性别、部门下拉筛选及一键重置。
   - **动态增改对话框**：切换岗位时动态展示对应薪资参数输入框，并实时预览“预计实发月薪”与完整输入合法性校验。
   - **统计分析看板**：展示总人数、男女比例、月薪总额/均值/最高/最低员工、按岗位统计表与按部门薪资汇总表。
   - **UTF-8 文件持久化与数据校验**：支持打开、保存、另存为（高精度保留小数提成比例与中文字符，严格校验数据合法性并兼容旧版数据格式）以及一键加载演示数据。

---

## 二、目录结构

```text
StaffPayManager/
├── .gitignore                       # Git 忽略构建产物、临时文件与本地 IDE 配置
├── CMakeLists.txt                   # CMake 构建配置（core 静态库 + Win32 GUI + 单元测试）
├── LICENSE                          # MIT 开源协议
├── README.md                        # 项目说明文档
├── build.ps1                        # Windows PowerShell 一键编译与单元测试脚本
├── resources/
│   ├── app.manifest                 # ComCtl32 v6 现代视觉样式与高 DPI 感知清单
│   └── app.rc                       # Windows 资源脚本
├── samples/
│   └── demo_employees.dat           # 可直接导入的 UTF-8 CM_DATA_V2 示例员工数据
├── src/
│   ├── main_gui.cpp                 # Win32 GUI 入口 (wWinMain)
│   ├── core/
│   │   ├── include/                 # Employee / Manager / Technician / Salesman / SalesManager / EmployeeSystem
│   │   └── src/                     # 核心业务逻辑与持久化实现
│   └── gui/
│       ├── include/                 # WinUtils / MainWindow / EmployeeDialog / StatisticsDialog
│       └── src/                     # Win32 原生窗口与对话框实现
└── tests/
    └── test_employee_system.cpp     # C++17 核心层单元测试
```

---

## 三、编译与运行

### 方式一：一键脚本编译（推荐，Windows 下仅需 MinGW `g++` + `windres`）

在项目根目录下执行：

```powershell
# 一键编译资源文件、Win32 GUI 与单元测试（启用 -Wall -Wextra -O2），并自动运行测试
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1

# 启动桌面 GUI 程序
.\build\EmployeeSystemGUI.exe
```

### 方式二：使用 CMake

> **前置条件**：若使用 MinGW 下的 CMake，需提前安装构建工具 `mingw32-make`（对应 `-G "MinGW Makefiles"`）或 `ninja`（对应 `-G "Ninja"`）；若本机仅安装了 `g++` 与 `windres`，请直接使用上方的 `.\build.ps1`。

```powershell
# Windows (MinGW Makefiles 或 Ninja，默认 Release 优化构建)
cmake -B build -G "MinGW Makefiles"
cmake --build build
ctest --test-dir build --output-on-failure -V
.\build\EmployeeSystemGUI.exe
```

在 Linux / macOS 下运行 `cmake` 时会自动跳过 `EmployeeSystemGUI`（Win32 目标），仅构建核心静态库 `employee_core` 与单元测试 `test_employee_system`：

```bash
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure -V
```

---

## 四、数据文件格式与示例数据

项目内置示例数据文件 `samples/demo_employees.dat`，可在程序界面点击 **打开文件** 直接导入体验。

数据文件采用 **UTF-8 编码 + 制表符（Tab）分隔** 的 `CM_DATA_V2` 格式：

- 首行固定为文件头：`CM_DATA_V2`
- 后续每行代表一名员工，共 9 个字段，格式如下：

```text
<岗位代码>\t<编号>\t<姓名>\t<性别>\t<部门>\t<职级>\t<参数1>\t<参数2>\t<参数3>
```

其中各岗位的参数含义为：
- `Manager`：`<参数1>=固定月薪`，`参数2/3` 为 `0`
- `Technician`：`<参数1>=月工时`，`<参数2>=时薪`，`参数3` 为 `0`
- `Salesman`：`<参数1>=销售额`，`<参数2>=提成比例(小数，如 0.04125 表示 4.125%)`，`参数3` 为 `0`
- `SalesManager`：`<参数1>=底薪`，`<参数2>=部门总销售额`，`<参数3>=部门提成比例(小数)`

---

## 五、开源协议

本项目基于 [MIT License](LICENSE) 开源。
