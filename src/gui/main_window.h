#pragma once

#include "process_table_widget.h" // Keep the ProcessInfo struct for the updateProcesses() slot
#include <QMainWindow>
#include <QString>

// Forward declarations of component classes to reduce cross-dependencies between headers
struct AppSettings;
class DashboardWidget;
class ProcessTableWidget;
class TopToolbar;
class DBusMonitorClient; // [CHANGE - Task 7 Hybrid] Replace DBusSignalClient with DBusMonitorClient (Push + Async Pull)
class QTabWidget;        // [NEW - Phase 7 Task 2] Bar holding 2 tabs: System Monitor and Browser
class BrowserWidget;     // [NEW - Phase 7 Task 2] Qt WebEngine browser widget

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

public slots:
    // Slot that receives the process list from DBusMonitorClient and pushes it down to ProcessTableWidget
    void updateProcesses(const std::vector<ProcessInfo>& processes);

private slots:
    void onRefreshClicked();
    void onOpenSettings();
    void onSettingsApplied(const AppSettings& newSettings);
    // [NEW - Phase 7 Task 3] Slot that receives the pageTitleChanged signal from BrowserWidget
    // whenever the web page's <title> changes, to update the "Browser" tab label.
    void onBrowserTitleChanged(const QString& title);

private:
    void applyTheme(const QString& theme);

    TopToolbar* toolbar_ = nullptr;
    DashboardWidget* dashboard_ = nullptr;
    ProcessTableWidget* processTable_ = nullptr;
    DBusMonitorClient* dbusClient_ = nullptr; // [CHANGE - Task 7 Hybrid] Coordinates the Hybrid D-Bus on the GUI Event Loop
    QTabWidget* tabWidget_ = nullptr;          // [NEW - Phase 7 Task 2] Central widget managing the tabs
    BrowserWidget* browserWidget_ = nullptr;   // [NEW - Phase 7 Task 2] Web browser tab
};