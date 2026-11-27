#pragma once // Ensures the header file is included only once per translation unit

#include "process_table_widget.h" // Defines the ProcessInfo struct used in the updateProcesses() slot signature
#include <QMainWindow>            // Standard main window class of Qt Widgets

// Forward declarations to reduce header dependencies between GUI classes
class DashboardWidget;    // Widget displaying the overall system metrics in the central area
class ProcessTableWidget; // Widget displaying the process list table (PID, NAME, STATE) for Task 7
class TopToolbar;         // Top toolbar containing the Refresh button
class SocketClient;       // Qt wrapper around UnixSocketClient and ClientData
class QThread;            // Separate background thread to run SocketWorker without freezing the UI
class SocketWorker;       // Worker that periodically fetches data via socket on the background thread

class MainWindow : public QMainWindow {
    Q_OBJECT // Mandatory macro for the class to use the Signal/Slot mechanism and Qt's Meta-Object system

public:
    explicit MainWindow(QWidget* parent = nullptr); // Initialize the UI, the process table widget, and signal/slot connections
    ~MainWindow() override;                         // Stop the background thread and safely clean up resources when the window is closed

public slots:
    // Slot receives the new process list from SocketWorker (via Qt::QueuedConnection) and pushes it into ProcessTableWidget
    void updateProcesses(const std::vector<ProcessInfo>& processes);

private slots:
    void onRefreshClicked(); // Slot handling when TopToolbar emits the refreshClicked() signal

private:
    TopToolbar* toolbar_ = nullptr;              // Top toolbar containing the Refresh button
    DashboardWidget* dashboard_ = nullptr;       // Area displaying the overall metrics (CPU, RAM, Disk, Process count)
    ProcessTableWidget* processTable_ = nullptr; // Table displaying the real process list for Task 7
    SocketClient* socketClient_ = nullptr;       // Wrapper communicating with monitor_service via Unix socket
    QThread* workerThread_ = nullptr;            // Background thread running SocketWorker separate from the GUI thread
    SocketWorker* worker_ = nullptr;             // Worker performing periodic data queries on the background thread
};