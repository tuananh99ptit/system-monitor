#include "main_window.h"          // Declares the MainWindow class
#include "dashboard_widget.h"     // Declares DashboardWidget (displays CPU, RAM, Disk, Process)
#include "dbus_signal_client.h"   // [New in Task 5] Declares DBusSignalClient (Event-Driven D-Bus Signals)
#include "process_table_widget.h" // Declares ProcessTableWidget (process table)
#include "settings_dialog.h"      // Declares SettingsDialog and the AppSettings struct
#include "top_toolbar.h"          // Declares TopToolbar (Refresh, Settings)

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

    // Read the user configuration saved in QSettings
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

    // Create DBusSignalClient right on the GUI thread (parent = this frees memory automatically)
    dbusClient_ = new DBusSignalClient(this);

    // Automatically sync the saved level (500ms) as soon as the app starts
    dbusClient_->SetRefreshInterval(initialSettings.refreshIntervalMs); 
    // Connection 1: When Service A emits SystemStatsUpdated -> update the 4 metric cards & CPU chart
    connect(dbusClient_, &DBusSignalClient::systemInfoReceived,
            dashboard_, &DashboardWidget::updateStatus);

    // Connection 2: When Service A emits ProcessListUpdated -> update the process table
    connect(dbusClient_, &DBusSignalClient::processListReceived,
            this, &MainWindow::updateProcesses);

    // Connection 3: Print a warning to the terminal if Service A isn't running or a D-Bus error occurs
    connect(dbusClient_, &DBusSignalClient::errorOccurred, this, [](const QString& err) {
        qWarning() << "[DBusSignalClient]" << err;
    });

    // Connect the buttons on the toolbar
    connect(toolbar_, &TopToolbar::refreshClicked, this, &MainWindow::onRefreshClicked);
    connect(toolbar_, &TopToolbar::settingsClicked, this, &MainWindow::onOpenSettings);

    // Register to receive D-Bus Signals immediately if autoConnect is enabled
    if (initialSettings.autoConnect) {
        dbusClient_->subscribe();
    } else {
        qDebug() << "Auto-connect disabled in settings; press Refresh to subscribe to D-Bus signals";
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

    // If autoConnect was previously disabled and not yet subscribed -> register to receive signals now
    if (!dbusClient_->isSubscribed()) {
        dbusClient_->subscribe();
        return;
    }

    // If already subscribed -> fetch data immediately once without waiting for the next broadcast cycle
    dbusClient_->refreshNow();
}

void MainWindow::onOpenSettings() {
    SettingsDialog dialog(this);

    connect(&dialog, &SettingsDialog::settingsApplied,
            this, &MainWindow::onSettingsApplied);

    dialog.exec();
}

// 2. In MainWindow::onSettingsApplied():
void MainWindow::onSettingsApplied(const AppSettings& newSettings) {
    applyTheme(newSettings.theme); // Update the Dark / Light UI

    // Print the configuration change message to the Client's terminal
    qInfo() << "[MainWindow] Settings saved -> Refresh interval:" << newSettings.refreshIntervalMs << "ms";

    if (dbusClient_) {
        dbusClient_->SetRefreshInterval(newSettings.refreshIntervalMs); // Push the new ms value down to Service A
        if (dbusClient_->isSubscribed()) {
            dbusClient_->refreshNow(); // Refresh data immediately for one cycle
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