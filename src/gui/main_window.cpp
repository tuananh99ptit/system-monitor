#include "main_window.h"          // MainWindow class declaration
#include "browser_widget.h"       // [NEW - Phase 7 Task 2] BrowserWidget declaration (Qt WebEngine)
#include "dashboard_widget.h"     // DashboardWidget declaration (displays CPU, RAM, Disk, Process)
#include "dbus_monitor_client.h"  // [CHANGE - Task 7 Hybrid] Include DBusMonitorClient instead of dbus_signal_client.h
#include "process_table_widget.h" // ProcessTableWidget declaration (process table)
#include "settings_dialog.h"      // SettingsDialog and AppSettings struct declaration
#include "top_toolbar.h"          // TopToolbar declaration (Refresh, Settings buttons)

#include <QDebug>
#include <QMetaType>
#include <QTabWidget>             // [NEW - Phase 7 Task 2] Provides the QTabWidget tab bar
#include <QVBoxLayout>
#include <QWidget>
#include <vector>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {

    // Register custom data types with Qt's Meta-Object system
    qRegisterMetaType<SystemInfo>("SystemInfo");
    qRegisterMetaType<std::vector<ProcessInfo>>("std::vector<ProcessInfo>");
    qRegisterMetaType<AppSettings>("AppSettings");

    // Read user settings saved in QSettings
    const AppSettings initialSettings = SettingsDialog::loadFromStorage();

    resize(1000, 700); // [CHANGE - Phase 7 Task 2] Widened from 800x600 so the Browser tab displays more comfortably
    setWindowTitle("System Monitor");
    applyTheme(initialSettings.theme);

    // [NEW - Phase 7 Task 2] Create QTabWidget as the central widget holding 2 tabs
    tabWidget_ = new QTabWidget(this);

    // [CHANGE - Phase 7 Task 2] Renamed centralContainer/mainLayout -> monitorTab/monitorLayout
    // to group the entire old System Monitor UI into the 1st tab
    auto* monitorTab = new QWidget(tabWidget_);
    auto* monitorLayout = new QVBoxLayout(monitorTab);

    toolbar_ = new TopToolbar(monitorTab);
    dashboard_ = new DashboardWidget(monitorTab);
    processTable_ = new ProcessTableWidget(monitorTab);

    monitorLayout->addWidget(toolbar_, 0);
    monitorLayout->addWidget(dashboard_, 0);
    monitorLayout->addWidget(processTable_, 1);
    monitorTab->setLayout(monitorLayout);

    // [NEW - Phase 7 Task 2] Add Tab 1: System Monitor (keeps all Phase 5–6 features intact)
    tabWidget_->addTab(monitorTab, QStringLiteral("System Monitor"));

    // [NEW - Phase 7 Task 2] Add Tab 2: Browser (embeds BrowserWidget from Task 1)
    browserWidget_ = new BrowserWidget(tabWidget_);
    tabWidget_->addTab(browserWidget_, QStringLiteral("Browser"));

    // [CHANGE - Phase 7 Task 2] Set tabWidget_ as the central widget instead of centralContainer
    setCentralWidget(tabWidget_);

    // [CHANGE - Task 7 Hybrid] Initialize DBusMonitorClient directly on the GUI thread
    // (parent = this automatically frees memory)
    dbusClient_ = new DBusMonitorClient(this);

    // [CHANGE - Task 7 Hybrid] Store the initial interval FIRST
    // (don't send D-Bus yet to avoid auto-starting the service when autoConnect=false)
    dbusClient_->setInitialInterval(initialSettings.refreshIntervalMs);

    // Connection 1: Receive overview data from SystemInfoUpdated signal
    // (or GetSystemInfo on open/Refresh)
    connect(dbusClient_, &DBusMonitorClient::systemInfoReceived,
            dashboard_, &DashboardWidget::updateStatus);

    // Connection 2: Receive process list from async RPC GetProcessList()
    // (Periodic pull >= 2000ms or Refresh)
    connect(dbusClient_, &DBusMonitorClient::processListReceived,
            this, &MainWindow::updateProcesses);

    // Connection 3: Connect warning BEFORE subscribe() to not miss startup errors
    connect(dbusClient_, &DBusMonitorClient::errorOccurred, this, [](const QString& err) {
        qWarning() << "[DBusMonitorClient]" << err;
    });

    // Connect the 2 buttons on the toolbar
    connect(toolbar_, &TopToolbar::refreshClicked, this, &MainWindow::onRefreshClicked);
    connect(toolbar_, &TopToolbar::settingsClicked, this, &MainWindow::onOpenSettings);

    // If autoConnect is enabled: subscribe() will listen to SystemInfoUpdated, start the table pull timer,
    // send the interval from QSettings to Service A (triggers D-Bus Activation) and call refreshNow().
    if (initialSettings.autoConnect) {
        dbusClient_->subscribe();
    } else {
        qDebug() << "Auto-connect disabled in settings; press Refresh to start Hybrid D-Bus client";
    }
}

MainWindow::~MainWindow() {
    if (dbusClient_) {
        dbusClient_->unsubscribe();
    }
}

void MainWindow::updateProcesses(const std::vector<ProcessInfo>& processes) {
    if (processTable_) {
        processTable_->updateProcesses(processes);
    }
}

void MainWindow::onRefreshClicked() {
    qDebug() << "Refresh requested";

    if (!dbusClient_) {
        return;
    }

    // If autoConnect was previously disabled so not subscribed -> activate Hybrid mode right now
    if (!dbusClient_->isSubscribed()) {
        dbusClient_->subscribe();
        return;
    }

    // If already subscribed -> immediately pull one round of both SystemInfo and ProcessList without waiting for the timer
    dbusClient_->refreshNow();
}

void MainWindow::onOpenSettings() {
    SettingsDialog dialog(this);

    connect(&dialog, &SettingsDialog::settingsApplied,
            this, &MainWindow::onSettingsApplied);

    dialog.exec();
}

void MainWindow::onSettingsApplied(const AppSettings& newSettings) {
    applyTheme(newSettings.theme); // Update Light/Dark theme

    qInfo() << "[MainWindow] Settings saved -> Refresh interval:" << newSettings.refreshIntervalMs << "ms";

    if (dbusClient_) {
        // Update the new interval (if not subscribed it will only be stored pending; if subscribed it will be pushed down to Service A)
        dbusClient_->SetRefreshInterval(newSettings.refreshIntervalMs);
        if (dbusClient_->isSubscribed()) {
            dbusClient_->refreshNow(); // Refresh the UI immediately for one round
        }
    }
}

void MainWindow::applyTheme(const QString& theme) {
    if (theme == QStringLiteral("light")) {
        setStyleSheet(QStringLiteral(
            "QMainWindow, QWidget { background-color: #f4f6f9; color: #1f242d; }"
            "QPushButton { background-color: #ffffff; border: 1px solid #c5cdd8; border-radius: 4px; padding: 4px 10px; }"
            "QTableView, QTableWidget { background-color: #ffffff; alternate-background-color: #eef2f6; gridline-color: #dce2ea; }"
            "QListWidget, QListView { background-color: #ffffff; color: #1f242d; alternate-background-color: #ffffff; border: 1px solid #c5cdd8; border-radius: 4px; }"
            "QListWidget::item, QListView::item { background-color: #ffffff; color: #1f242d; padding: 4px 8px; }"
            "QListWidget::item:hover, QListView::item:hover { background-color: #eef2f6; color: #1f242d; }"
            "QListWidget::item:selected, QListView::item:selected { background-color: #2563eb; color: #ffffff; }"
            // [NEW - Phase 7 Task 2] Style for the tab bar in Light mode
            "QTabWidget::pane { border: 1px solid #c5cdd8; top: -1px; background-color: #f4f6f9; }"
            "QTabBar::tab { background-color: #e6ebf2; color: #475569; border: 1px solid #c5cdd8; padding: 6px 16px; margin-right: 2px; border-top-left-radius: 4px; border-top-right-radius: 4px; }"
            "QTabBar::tab:hover { background-color: #eef2f6; color: #1f242d; }"
            "QTabBar::tab:selected { background-color: #f4f6f9; color: #1f242d; border-bottom-color: #f4f6f9; border-top: 2px solid #2563eb; }"
        ));
    } else {
        setStyleSheet(QStringLiteral(
            "QMainWindow, QWidget { background-color: #1e222a; color: #e4e8f0; }"
            "QPushButton { background-color: #2b313c; border: 1px solid #3f4756; border-radius: 4px; padding: 4px 10px; }"
            "QTableView, QTableWidget { background-color: #232832; alternate-background-color: #292f3b; gridline-color: #343b48; }"
            "QListWidget, QListView { background-color: #232832; color: #e4e8f0; alternate-background-color: #232832; border: 1px solid #383f4d; border-radius: 4px; }"
            "QListWidget::item, QListView::item { background-color: #232832; color: #e4e8f0; padding: 4px 8px; }"
            "QListWidget::item:hover, QListView::item:hover { background-color: #2c3340; color: #ffffff; }"
            "QListWidget::item:selected, QListView::item:selected { background-color: #2563eb; color: #ffffff; }"
            // [NEW - Phase 7 Task 2] Style for the tab bar in Dark mode
            "QTabWidget::pane { border: 1px solid #383f4d; top: -1px; background-color: #1e222a; }"
            "QTabBar::tab { background-color: #232832; color: #9aa4b2; border: 1px solid #383f4d; padding: 6px 16px; margin-right: 2px; border-top-left-radius: 4px; border-top-right-radius: 4px; }"
            "QTabBar::tab:hover { background-color: #2c3340; color: #e4e8f0; }"
            "QTabBar::tab:selected { background-color: #1e222a; color: #ffffff; border-bottom-color: #1e222a; border-top: 2px solid #2563eb; }"
        ));
    }
}