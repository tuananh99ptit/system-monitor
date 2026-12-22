#include "main_window.h"          // MainWindow class declaration
#include "dashboard_widget.h"     // DashboardWidget declaration (displays CPU, RAM, Disk, Process)
#include "dbus_monitor_client.h"  // [CHANGE - Task 7 Hybrid] Include DBusMonitorClient instead of dbus_signal_client.h
#include "process_table_widget.h" // ProcessTableWidget declaration (process table)
#include "settings_dialog.h"      // SettingsDialog and AppSettings struct declaration
#include "top_toolbar.h"          // TopToolbar declaration (Refresh, Settings buttons)

#include <QDebug>
#include <QMetaType>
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

    resize(800, 600);
    setWindowTitle("System Monitor");
    applyTheme(initialSettings.theme);

    auto* centralContainer = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(centralContainer);

    toolbar_ = new TopToolbar(centralContainer);
    dashboard_ = new DashboardWidget(centralContainer);
    processTable_ = new ProcessTableWidget(centralContainer);

    mainLayout->addWidget(toolbar_, 0);
    mainLayout->addWidget(dashboard_, 0);
    mainLayout->addWidget(processTable_, 1);
    centralContainer->setLayout(mainLayout);
    setCentralWidget(centralContainer);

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
        ));
    }
}