# Tạo thư viện tĩnh service_lib chứa logic D-Bus Service (tương tự monitor_lib, ipc_lib)
add_library(service_lib STATIC
    dbus_service.cpp
    dbus_service.h
)

# Khai báo thư mục include để các module khác gọi được #include "service/dbus_service.h"
target_include_directories(service_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Liên kết service_lib với Qt6::Core (QObject, QTimer) và Qt6::DBus (QDBusConnection)
# Dùng PUBLIC để target nào link service_lib (như monitor_service) tự động có luôn header của Qt6::DBus
target_link_libraries(service_lib PUBLIC
    Qt6::Core
    Qt6::DBus
    monitor_lib
)