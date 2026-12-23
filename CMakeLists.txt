cmake_minimum_required(VERSION 3.10)
project(system_monitor VERSION 1.0 LANGUAGES CXX)

# Enforce C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# ==============================================================================
# QT6 CONFIGURATION (For Phase 5 GUI - Automate Q_OBJECT macros)
# ==============================================================================
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets DBus)

# ==============================================================================
# 1. ADD SUBDIRECTORIES (MODULES)
# ==============================================================================
add_subdirectory(src/common)
add_subdirectory(src/cpu)
add_subdirectory(src/memory)
add_subdirectory(src/disk)
add_subdirectory(src/process)
add_subdirectory(src/app)
add_subdirectory(src/monitor)
add_subdirectory(src/ui)
add_subdirectory(src/signal)
add_subdirectory(src/service)
add_subdirectory(src/apps)
add_subdirectory(src/ipc)
add_subdirectory(src/gui)

# ==============================================================================
# 2. CREATE MAIN APPLICATION EXECUTABLE
# ==============================================================================
add_executable(system_monitor src/main.cpp)
target_link_libraries(system_monitor PRIVATE app_lib)
target_link_libraries(system_monitor PRIVATE monitor_lib ui_lib)
target_link_libraries(system_monitor PRIVATE monitor_lib signal_lib)

# ==============================================================================
# 3. CREATE UNIT TEST TARGETS (IN TESTS/ DIRECTORY)
# ==============================================================================
add_executable(test_common tests/test_common.cpp)
target_link_libraries(test_common PRIVATE common)

add_executable(test_logger tests/test_logger.cpp)
target_link_libraries(test_logger PRIVATE app_lib)

add_executable(test_monitor_data tests/test_monitor_data.cpp)   
target_link_libraries(test_monitor_data PRIVATE monitor_lib)

add_executable(test_monitor_worker tests/test_monitor_worker.cpp)
target_link_libraries(test_monitor_worker PRIVATE monitor_lib)

add_executable(test_real_data tests/test_real_data.cpp)
target_link_libraries(test_real_data PRIVATE monitor_lib ui_lib)

add_executable(test_shutdown tests/test_shutdown.cpp)
target_link_libraries(test_shutdown PRIVATE signal_lib)

add_executable(test_protocol tests/test_protocol.cpp)
target_link_libraries(test_protocol PRIVATE ipc_lib)

# [Mới - Phase 7 Task 4] Unit test cho BrowserStorage (lưu JSON + QSettings)
add_executable(test_browser_storage
    tests/test_browser_storage.cpp
    src/gui/browser_storage.cpp
)
# Để test_browser_storage.cpp tìm được #include "browser_storage.h"
target_include_directories(test_browser_storage PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gui
)
# Chỉ link Qt6::Core cho nhẹ và build nhanh (không kéo theo WebEngine/Chromium/DBus)
target_link_libraries(test_browser_storage PRIVATE Qt6::Core)

install(TARGETS monitor_gui
RUNTIME DESTINATION bin
)

if(TARGET monitor_service)
install(TARGETS monitor_service
    RUNTIME DESTINATION bin
)
endif()

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/packaging/system-monitor.desktop"
DESTINATION share/applications
)

set(CPACK_PACKAGE_NAME "system-monitor")
set(CPACK_PACKAGE_VENDOR "system-monitor")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_GENERATOR "TGZ")
include(CPack)

# Cài đặt 2 file thực thi vào /usr/local/bin
install(TARGETS monitor_service monitor_gui
    RUNTIME DESTINATION bin
)

# Cài đặt cấu hình D-Bus Activation & systemd user unit (Session Bus)
install(FILES packaging/com.systemmonitor.Service.service
    DESTINATION share/dbus-1/services
)
install(FILES packaging/monitor.service
    DESTINATION lib/systemd/user
)

# Cài đặt chính sách phân quyền System Bus vào /etc/dbus-1/system.d/
install(FILES packaging/com.systemmonitor.Service.conf
    DESTINATION /etc/dbus-1/system.d
)