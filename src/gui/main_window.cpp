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

    resize(1000, 700); // Widened from 800x600 so the Browser tab displays comfortably
    setWindowTitle("System Monitor");
    applyTheme(initialSettings.theme);

    // Create QTabWidget as the central widget holding 2 tabs
    tabWidget_ = new QTabWidget(this);

    // Group the entire System Monitor UI into the 1st tab
    auto* monitorTab = new QWidget(tabWidget_);
    auto* monitorLayout = new QVBoxLayout(monitorTab);

    toolbar_ = new TopToolbar(monitorTab);
    dashboard_ = new DashboardWidget(monitorTab);
    processTable_ = new ProcessTableWidget(monitorTab);

    monitorLayout->addWidget(toolbar_, 0);
    monitorLayout->addWidget(dashboard_, 0);
    monitorLayout->addWidget(processTable_, 1);

    tabWidget_->addTab(monitorTab, QStringLiteral("System Monitor"));

    // Embed BrowserWidget as Tab 2 (automatically loads homeUrl from QSettings)
    browserWidget_ = new BrowserWidget(tabWidget_);
    tabWidget_->addTab(browserWidget_, QStringLiteral("Browser"));

    // Sync web page <title> changes to the Browser tab label and tooltip
    connect(browserWidget_, &BrowserWidget::pageTitleChanged,
            this, &MainWindow::onBrowserTitleChanged);

    setCentralWidget(tabWidget_);

    // Initialize DBusMonitorClient directly on the GUI thread
    dbusClient_ = new DBusMonitorClient(this);

    // Store initial interval BEFORE subscribe() to avoid auto-starting service when autoConnect=false
    dbusClient_->setInitialInterval(initialSettings.refreshIntervalMs);

    connect(dbusClient_, &DBusMonitorClient::systemInfoReceived,
            dashboard_, &DashboardWidget::updateStatus);

    connect(dbusClient_, &DBusMonitorClient::processListReceived,
            this, &MainWindow::updateProcesses);

    connect(dbusClient_, &DBusMonitorClient::errorOccurred, this, [](const QString& err) {
        qWarning() << "[DBusMonitorClient]" << err;
    });

    connect(toolbar_, &TopToolbar::refreshClicked, this, &MainWindow::onRefreshClicked);
    connect(toolbar_, &TopToolbar::settingsClicked, this, &MainWindow::onOpenSettings);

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

    if (!dbusClient_->isSubscribed()) {
        dbusClient_->subscribe();
        return;
    }

    dbusClient_->refreshNow();
}

void MainWindow::onOpenSettings() {
    SettingsDialog dialog(this);

    connect(&dialog, &SettingsDialog::settingsApplied,
            this, &MainWindow::onSettingsApplied);

    dialog.exec();
}

void MainWindow::onSettingsApplied(const AppSettings& newSettings) {
    applyTheme(newSettings.theme);

    // [NEW - Phase 7 Task 5] Hot-update the Home URL for the Browser tab right after saving Settings
    // so pressing Home navigates to the new page without restarting the application.
    if (browserWidget_) {
        browserWidget_->setHomeUrl(newSettings.homeUrl);
    }

    qInfo() << "[MainWindow] Settings saved -> Refresh interval:" << newSettings.refreshIntervalMs << "ms";

    if (dbusClient_) {
        dbusClient_->SetRefreshInterval(newSettings.refreshIntervalMs);
        if (dbusClient_->isSubscribed()) {
            dbusClient_->refreshNow();
        }
    }
}

void MainWindow::onBrowserTitleChanged(const QString& title) {
    if (!tabWidget_ || !browserWidget_) {
        return;
    }

    const int tabIndex = tabWidget_->indexOf(browserWidget_);
    if (tabIndex == -1) {
        return;
    }

    const QString cleanTitle = title.trimmed();
    if (cleanTitle.isEmpty()) {
        tabWidget_->setTabText(tabIndex, QStringLiteral("Browser"));
        tabWidget_->setTabToolTip(tabIndex, QString());
        return;
    }

    // Trim first before escaping '&' -> '&&' to avoid splitting the "&&" sequence
    QString tabLabel = (cleanTitle.length() > 20)
        ? cleanTitle.left(20) + QStringLiteral("...")
        : cleanTitle;
    tabLabel.replace(QLatin1Char('&'), QStringLiteral("&&"));

    tabWidget_->setTabText(tabIndex, tabLabel);
    tabWidget_->setTabToolTip(tabIndex, cleanTitle);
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
            "QTabWidget::pane { border: 1px solid #c5cdd8; top: -1px; background-color: #f4f6f9; }"
            "QTabBar::tab { background-color: #e6ebf2; color: #475569; border: 1px solid #c5cdd8; padding: 6px 16px; margin-right: 2px; border-top-left-radius: 4px; border-top-right-radius: 4px; }"
            "QTabBar::tab:hover { background-color: #eef2f6; color: #1f242d; }"
            "QTabBar::tab:selected { background-color: #f4f6f9; color: #1f242d; border-bottom-color: #f4f6f9; border-top: 2px solid #2563eb; }"
            "QPushButton:disabled { color: #9aa4b2; background-color: #eef2f6; border-color: #dce2ea; }"
            "QLineEdit { background-color: #ffffff; color: #1f242d; border: 1px solid #c5cdd8; border-radius: 4px; padding: 4px 8px; }"
            "QProgressBar { border: none; background-color: transparent; }"
            "QProgressBar::chunk { background-color: #2563eb; }"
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
            "QTabWidget::pane { border: 1px solid #383f4d; top: -1px; background-color: #1e222a; }"
            "QTabBar::tab { background-color: #232832; color: #9aa4b2; border: 1px solid #383f4d; padding: 6px 16px; margin-right: 2px; border-top-left-radius: 4px; border-top-right-radius: 4px; }"
            "QTabBar::tab:hover { background-color: #2c3340; color: #e4e8f0; }"
            "QTabBar::tab:selected { background-color: #1e222a; color: #ffffff; border-bottom-color: #1e222a; border-top: 2px solid #2563eb; }"
            "QPushButton:disabled { color: #5c6574; background-color: #232832; border-color: #303744; }"
            "QLineEdit { background-color: #161920; color: #e4e8f0; border: 1px solid #3f4756; border-radius: 4px; padding: 4px 8px; }"
            "QProgressBar { border: none; background-color: transparent; }"
            "QProgressBar::chunk { background-color: #3b82f6; }"
        ));
    }
}