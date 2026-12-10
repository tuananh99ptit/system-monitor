#include "main_window.h"          // Declares the MainWindow class
#include "dashboard_widget.h"     // Declares DashboardWidget (displays CPU, RAM, Disk, Process)
#include "dbus_polling_client.h"  // Declares DBusPollingClient (replaces socket_worker.h)
#include "process_table_widget.h" // Declares ProcessTableWidget (displays the process table)
#include "settings_dialog.h"      // Declares SettingsDialog and the AppSettings struct
#include "top_toolbar.h"          // Declares TopToolbar (Refresh, Settings buttons)

#include <QDebug>                 // Use qDebug() / qWarning() to print logs for tracing execution flow
#include <QMetaType>              // Use qRegisterMetaType() to register custom data types with Qt
#include <QVBoxLayout>            // Arrange widgets vertically (Toolbar -> Dashboard -> ProcessTable)
#include <QWidget>                // Central widget (centralContainer) of QMainWindow
#include <vector>                 // Provides std::vector<ProcessInfo>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {

    // Register custom data types with Qt's Meta-Object system
    qRegisterMetaType<SystemInfo>("SystemInfo");
    qRegisterMetaType<std::vector<ProcessInfo>>("std::vector<ProcessInfo>");
    qRegisterMetaType<AppSettings>("AppSettings");

    // Read the saved configuration from QSettings (or use defaults on the first run)
    const AppSettings initialSettings = SettingsDialog::loadFromStorage();

    resize(800, 600);                  // Set the initial window size to 800x600 px
    setWindowTitle("System Monitor");  // Set the window title
    applyTheme(initialSettings.theme); // Apply the Dark or Light theme according to the configuration

    // Build the main UI layout in three vertically stacked parts: Toolbar -> Dashboard -> ProcessTable
    auto* centralContainer = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(centralContainer);

    toolbar_ = new TopToolbar(centralContainer);
    dashboard_ = new DashboardWidget(centralContainer);
    processTable_ = new ProcessTableWidget(centralContainer);

    mainLayout->addWidget(toolbar_, 0);      // stretch = 0: keep the toolbar's compact height
    mainLayout->addWidget(dashboard_, 0);    // stretch = 0: keep the overall metrics area's height
    mainLayout->addWidget(processTable_, 1); // stretch = 1: the process table takes all remaining space
    centralContainer->setLayout(mainLayout);
    setCentralWidget(centralContainer);

    // Create DBusPollingClient right on the GUI thread (parent = this so Qt frees it when the window closes)
    dbusClient_ = new DBusPollingClient(this);
    // Set the refresh interval (ms) read from QSettings
    dbusClient_->setPollingInterval(initialSettings.refreshIntervalMs);

    // Connection 1: When SystemInfo is received from D-Bus -> immediately update the 4 metric cards & CPU chart
    connect(dbusClient_, &DBusPollingClient::systemInfoReceived,
            dashboard_, &DashboardWidget::updateStatus);

    // Connection 2: When the process list is received from D-Bus -> immediately update the ProcessTableWidget table
    connect(dbusClient_, &DBusPollingClient::processListReceived,
            this, &MainWindow::updateProcesses);

    // Connection 3: Print a warning to the terminal if Service A isn't running or the D-Bus call fails
    connect(dbusClient_, &DBusPollingClient::errorOccurred, this, [](const QString& err) {
        qWarning() << "[DBusClient]" << err;
    });

    // Connect the buttons on the TopToolbar
    connect(toolbar_, &TopToolbar::refreshClicked, this, &MainWindow::onRefreshClicked);
    connect(toolbar_, &TopToolbar::settingsClicked, this, &MainWindow::onOpenSettings);

    // If autoConnect is enabled in the configuration -> start the D-Bus polling loop immediately
    if (initialSettings.autoConnect) {
        dbusClient_->startPolling();
    } else {
        qDebug() << "Auto-connect disabled in settings; press Refresh to start D-Bus polling";
    }
}

MainWindow::~MainWindow() {
    // Stop the polling timer when the window closes (dbusClient_'s memory is freed automatically by its QObject parent)
    if (dbusClient_) {
        dbusClient_->stopPolling();
    }
}

void MainWindow::updateProcesses(const std::vector<ProcessInfo>& processes) {
    if (processTable_) {
        processTable_->updateProcesses(processes); // Push the new process list into the table's model
    }
}

void MainWindow::onRefreshClicked() {
    qDebug() << "Refresh requested";

    if (!dbusClient_) {
        return;
    }

    // If autoConnect was previously disabled and polling isn't running -> start the polling cycle immediately
    if (!dbusClient_->isPolling()) {
        dbusClient_->startPolling();
        return;
    }

    // If polling is already running -> send one asynchronous D-Bus call immediately without waiting for the next cycle
    dbusClient_->pollNow();
}

void MainWindow::onOpenSettings() {
    SettingsDialog dialog(this); // Create the settings dialog

    // Connect the settingsApplied signal to apply the configuration as soon as the user clicks Save
    connect(&dialog, &SettingsDialog::settingsApplied,
            this, &MainWindow::onSettingsApplied);

    dialog.exec(); // Show the dialog modally (blocks interaction with the main window until it is closed)
}

void MainWindow::onSettingsApplied(const AppSettings& newSettings) {
    applyTheme(newSettings.theme); // Update the Dark / Light UI immediately

    if (dbusClient_) {
        // Update the new timer interval (ms)
        dbusClient_->setPollingInterval(newSettings.refreshIntervalMs);
        // If polling is active, fetch new data immediately according to the newly changed interval
        if (dbusClient_->isPolling()) {
            dbusClient_->pollNow();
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