# Find the Qt6 DBus component in addition to the existing Core, Widgets, and Charts
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Charts DBus WebEngineWidgets)

# Create an empty list variable to hold the paths of the auto-generated C++ files
set(DBUS_PROXY_SOURCES)

# Call the qdbusxml2cpp tool to read Service A's XML contract file and generate the Client-side Proxy class
# - Parameter 1: variable holding the output file list (monitor_proxy.h, monitor_proxy.cpp)
# - Parameter 2: path to the XML file defining the com.systemmonitor.Monitor interface
# - Parameter 3: base name prefix of the generated files (located in build-dbus/src/gui/)
qt6_add_dbus_interface(DBUS_PROXY_SOURCES
    ${CMAKE_SOURCE_DIR}/dbus/com.systemmonitor.Monitor.xml
    monitor_proxy
)

# Gather all source code of the gui_lib UI library
add_library(gui_lib STATIC
    main_window.cpp
    main_window.h
    dashboard_widget.cpp
    dashboard_widget.h
    top_toolbar.cpp
    top_toolbar.h
    dbus_polling_client.cpp       # Kept because the XML still has GetSystemInfo & GetProcessList
    dbus_polling_client.h
    # [Task 7 Hybrid] Removed from the build list (files are still kept in the folder for reference from Task 4-5)
    # dbus_signal_client.cpp
    # dbus_signal_client.h
    dbus_monitor_client.h         # [New in Task 7] Declaration of the DBusMonitorClient class (Hybrid)
    dbus_monitor_client.cpp       # [New in Task 7] Implementation of the DBusMonitorClient class (Hybrid)
    ${DBUS_PROXY_SOURCES}         # monitor_proxy.h/.cpp auto-generated from the new XML
    process_table_widget.h
    process_table_widget.cpp
    process_model.h
    process_model.cpp
    process_filter_proxy_model.h
    process_filter_proxy_model.cpp
    cpu_chart_widget.h
    cpu_chart_widget.cpp
    settings_dialog.h
    settings_dialog.cpp
    browser_widget.h              # [New - Phase 7 Task 1] Minimal browser frame
    browser_widget.cpp            # [New - Phase 7 Task 1] QWebEngineView implementation
    browser_storage.h             # [New - Phase 7 Task 4] Declaration of the JSON + QSettings storage class
    browser_storage.cpp           # [New - Phase 7 Task 4] Atomic QSaveFile write implementation
)

# Declare the include directories for gui_lib and targets linking to it
target_include_directories(gui_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}   # To find hand-written .h files in src/gui/
    ${CMAKE_CURRENT_BINARY_DIR}   # REQUIRED: so the compiler can find the auto-generated "monitor_proxy.h"
)

# Link the dependency libraries of gui_lib
target_link_libraries(gui_lib PUBLIC
    Qt6::Core                     # Provides QObject, QTimer, QVariantMap...
    Qt6::Widgets                  # Provides QMainWindow, QWidget, QTableView...
    Qt6::Charts                   # Provides the CPU history chart
    Qt6::DBus                     # Provides QDBusConnection, QDBusPendingCallWatcher, QDBusAbstractInterface...
    Qt6::WebEngineWidgets         # [New - Phase 7 Task 1] Provides QWebEngineView (linked only on Client B)
    monitor_lib                   # Provides the SystemInfo struct definition in monitor_data.h (replaces the old ipc_lib)
)