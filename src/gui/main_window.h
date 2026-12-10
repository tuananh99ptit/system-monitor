#pragma once

#include "process_table_widget.h" // Kept to use the ProcessInfo struct in the updateProcesses() function signature
#include <QMainWindow>            // Standard main window class of Qt Widgets
#include <QString>                // String type used for the UI theme name (Dark / Light)

// Forward declarations of component classes to reduce cross-header dependencies
struct AppSettings;              // Struct storing the configuration read/written from QSettings
class DashboardWidget;           // Widget displaying the 4 overall metrics and the CPU chart
class ProcessTableWidget;        // Widget displaying the process list table (PID, NAME, STATE)
class TopToolbar;               // Top toolbar containing the Refresh and Settings buttons
class DBusPollingClient;        // New asynchronous D-Bus communication class (replaces SocketClient, QThread, SocketWorker)

class MainWindow : public QMainWindow {
    Q_OBJECT // Mandatory macro for MainWindow to define and connect signals/slots

public:
    explicit MainWindow(QWidget* parent = nullptr); // Initialize the UI and wire up DBusPollingClient
    ~MainWindow() override;                         // Stop polling safely when the window closes

public slots:
    // Slot receiving the process list from DBusPollingClient and pushing it into ProcessTableWidget
    void updateProcesses(const std::vector<ProcessInfo>& processes);

private slots:
    void onRefreshClicked();                                // Handle when the user clicks the Refresh button on TopToolbar
    void onOpenSettings();                                  // Open the SettingsDialog
    void onSettingsApplied(const AppSettings& newSettings); // Apply the theme and refresh interval immediately after saving Settings

private:
    void applyTheme(const QString& theme);                  // Apply the Dark / Light color palette to the whole window

    TopToolbar* toolbar_ = nullptr;              // Pointer to the toolbar
    DashboardWidget* dashboard_ = nullptr;       // Pointer to the overall metrics area
    ProcessTableWidget* processTable_ = nullptr; // Pointer to the process table
    DBusPollingClient* dbusClient_ = nullptr;    // Pointer to the D-Bus polling coordinator on the GUI thread
};