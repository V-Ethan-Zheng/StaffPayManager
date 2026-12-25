$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildDir = Join-Path $root "build"
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null

$commonFlags = @(
    "-std=c++17",
    "-Wall",
    "-Wextra",
    "-O2",
    "-finput-charset=UTF-8",
    "-fexec-charset=UTF-8",
    "-I$root\src\core\include"
)

$coreSources = @(
    "$root\src\core\src\Employee.cpp",
    "$root\src\core\src\Manager.cpp",
    "$root\src\core\src\Technician.cpp",
    "$root\src\core\src\Salesman.cpp",
    "$root\src\core\src\SalesManager.cpp",
    "$root\src\core\src\EmployeeSystem.cpp"
)

$guiSources = @(
    "$root\src\main_gui.cpp",
    "$root\src\gui\src\WinUtils.cpp",
    "$root\src\gui\src\MainWindow.cpp",
    "$root\src\gui\src\EmployeeDialog.cpp",
    "$root\src\gui\src\StatisticsDialog.cpp"
)

Write-Host "[1/3] Compiling Windows manifest resource..." -ForegroundColor Cyan
$resObj = Join-Path $buildDir "app.res.o"
& windres "$root\resources\app.rc" -O coff -o $resObj
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "[2/3] Compiling EmployeeSystemGUI.exe..." -ForegroundColor Cyan
$guiExe = Join-Path $buildDir "EmployeeSystemGUI.exe"
$guiArgs = $commonFlags + @(
    "-I$root\src\gui\include",
    "-DUNICODE",
    "-D_UNICODE",
    "-DNOMINMAX",
    "-DWIN32_LEAN_AND_MEAN",
    "-mwindows",
    "-municode"
) + $coreSources + $guiSources + @(
    $resObj,
    "-lcomctl32",
    "-lcomdlg32",
    "-lgdi32",
    "-luser32",
    "-static-libgcc",
    "-static-libstdc++",
    "-o", $guiExe
)
& g++ @guiArgs
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "[3/3] Compiling and running unit tests..." -ForegroundColor Cyan
$testExe = Join-Path $buildDir "test_employee_system.exe"
$testArgs = $commonFlags + $coreSources + @(
    "$root\tests\test_employee_system.cpp",
    "-static-libgcc",
    "-static-libstdc++",
    "-o", $testExe
)
& g++ @testArgs
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& $testExe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "`nBuild succeeded! Executable: $guiExe" -ForegroundColor Green
