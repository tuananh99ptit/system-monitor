#pragma once 

#include "process_table_widget.h" // Defines the ProcessInfo struct used in the updateProcesses() slot signature
#include <QMainWindow>            // Standard Qt Widgets main window class
#include <QString>                // Standard Qt string type (used for the theme name)

// Forward declarations to reduce header dependencies between GUI classes
struct AppSettings;       // Configuration struct saved by SettingsDialog / QSettings
class DashboardWidget;    // Widget displaying the system's overview metrics in the central area
class ProcessTableWidget; // Widget displaying the process list table (PID, NAME, STATE) for Task 7
class TopToolbar;         // Top toolbar containing the Refresh button (and Settings button)
class SocketClient;       // Qt wrapper class around UnixSocketClient and ClientData
class QThread;            // Dedicated background thread running SocketWorker so the UI doesn't freeze
class SocketWorker;       // Worker periodically fetching data via socket on the background thread

class MainWindow : public QMainWindow {
    Q_OBJECT // Mandatory macro for the class to use the Signal/Slot mechanism and Qt's Meta-Object system

public:
    explicit MainWindow(QWidget* parent = nullptr); // Initializes the UI, configuration, process table, and signal/slot connections
    ~MainWindow() override;                         // Stops the background thread and safely releases resources when the window closes

public slots:
    // Slot receiving the new process list from SocketWorker (via Qt::QueuedConnection) and pushing it to ProcessTableWidget
    void updateProcesses(const std::vector<ProcessInfo>& processes);

private slots:
    void onRefreshClicked(); // Slot handling when TopToolbar emits the refreshClicked() signal
    void onOpenSettings();   // Slot opening the SettingsDialog for the user to edit and save the configuration (Task 10)
    void onSettingsApplied(const AppSettings& newSettings); // Slot applying the new theme and refresh interval immediately upon saving

private:
    void applyTheme(const QString& theme); // Applies the Dark / Light theme to the main window

    TopToolbar* toolbar_ = nullptr;              // Top toolbar containing the Refresh button (and Settings button)
    DashboardWidget* dashboard_ = nullptr;       // Area displaying overview metrics (CPU, RAM, Disk, Process count)
    ProcessTableWidget* processTable_ = nullptr; // Table displaying the actual process list for Task 7
    SocketClient* socketClient_ = nullptr;       // Communication layer with monitor_service via Unix socket
    QThread* workerThread_ = nullptr;            // Background thread running SocketWorker separate from the GUI thread
    SocketWorker* worker_ = nullptr;             // Worker performing periodic data queries on the background thread
};