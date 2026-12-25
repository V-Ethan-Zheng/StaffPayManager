cmake_minimum_required(VERSION 3.16)
project(EmployeeSystemGUI VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(MINGW OR CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8)
elseif(MSVC)
    add_compile_options(/W4 /utf-8)
endif()

# Core domain library (shared by GUI and unit tests)
add_library(employee_core STATIC
    src/core/src/Employee.cpp
    src/core/src/Manager.cpp
    src/core/src/Technician.cpp
    src/core/src/Salesman.cpp
    src/core/src/SalesManager.cpp
    src/core/src/EmployeeSystem.cpp
)

target_include_directories(employee_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/include
)

# Windows native Win32 GUI executable
if(WIN32)
    add_executable(EmployeeSystemGUI WIN32
        src/main_gui.cpp
        src/gui/src/WinUtils.cpp
        src/gui/src/MainWindow.cpp
        src/gui/src/EmployeeDialog.cpp
        src/gui/src/StatisticsDialog.cpp
        resources/app.rc
    )

    target_include_directories(EmployeeSystemGUI PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/gui/include
    )

    target_compile_definitions(EmployeeSystemGUI PRIVATE
        UNICODE
        _UNICODE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )

    target_link_libraries(EmployeeSystemGUI PRIVATE
        employee_core
        comctl32
        comdlg32
        gdi32
        user32
    )

    if(MINGW)
        target_link_options(EmployeeSystemGUI PRIVATE -municode -static-libgcc -static-libstdc++)
    endif()
endif()

# Unit tests
enable_testing()
add_executable(test_employee_system
    tests/test_employee_system.cpp
)
target_link_libraries(test_employee_system PRIVATE employee_core)
if(MINGW)
    target_link_options(test_employee_system PRIVATE -static-libgcc -static-libstdc++)
endif()

add_test(NAME EmployeeSystemUnitTests COMMAND test_employee_system)
