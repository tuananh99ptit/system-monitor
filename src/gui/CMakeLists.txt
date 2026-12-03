find_package(Qt6 REQUIRED COMPONENTS Core Widgets Charts)

add_library(gui_lib STATIC
    main_window.cpp
    main_window.h
    dashboard_widget.cpp
    dashboard_widget.h
    top_toolbar.cpp
    top_toolbar.h
    socket_client.cpp
    socket_client.h
    socket_worker.cpp
    socket_worker.h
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
)

target_include_directories(gui_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(gui_lib PUBLIC
    Qt6::Core
    Qt6::Widgets
    Qt6::Charts
    ipc_lib
)