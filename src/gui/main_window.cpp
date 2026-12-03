#include "main_window.h"          // Declares the MainWindow class (main window inheriting from QMainWindow)
#include "dashboard_widget.h"     // Declares DashboardWidget displaying overview metrics (CPU, RAM, Disk, Process)
#include "process_table_widget.h" // Declares ProcessTableWidget displaying the actual process table (PID, NAME, STATE) for Task 7
#include "settings_dialog.h"      // Declares SettingsDialog and the AppSettings struct for Task 10 (QSettings)
#include "socket_worker.h"        // Declares SocketWorker running in the background to fetch data via socket without blocking the UI
#include "top_toolbar.h"          // Declares TopToolbar containing control buttons such as Refresh

#include <QDebug>                 // Uses qDebug() / qWarning() to write logs for flow tracing and debugging
#include <QMetaObject>            // Uses QMetaObject::invokeMethod() to safely invoke slots on workerThread_ from the GUI thread
#include <QMetaType>              // Uses qRegisterMetaType() to safely pass data types across threads via signal/slot
#include <QThread>                // Manages the background thread workerThread_ separate from the main GUI thread
#include <QVBoxLayout>            // Arranges child widgets vertically (Toolbar -> Dashboard -> ProcessTable)
#include <QWidget>                // Provides the central widget (centralContainer) for QMainWindow
#include <vector>                 // Provides std::vector for the ProcessInfo list

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) { // Calls the base class QMainWindow constructor and assigns the parent widget if provided
        
    qRegisterMetaType<SystemInfo>("SystemInfo"); // Registers SystemInfo to safely pass it via QueuedConnection
    qRegisterMetaType<std::vector<ProcessInfo>>("std::vector<ProcessInfo>"); // Registers the ProcessInfo list for cross-thread signal/slot (Task 7)
    qRegisterMetaType<AppSettings>("AppSettings"); // Registers AppSettings for the settingsApplied signal of SettingsDialog (Task 10)

    // Reads the saved configuration from QSettings (or uses default values on first run)
    const AppSettings initialSettings = SettingsDialog::loadFromStorage();

    resize(800, 600);                 // Sets the initial size of the main window (800x600 px)
    setWindowTitle("System Monitor"); // Sets the title displayed on the window title bar
    applyTheme(initialSettings.theme); // Applies the Dark / Light theme according to the saved configuration

    auto* centralContainer = new QWidget(this);           // Creates the central widget owned by MainWindow
    auto* mainLayout = new QVBoxLayout(centralContainer); // Creates a vertical layout stacking the components from top to bottom

    toolbar_ = new TopToolbar(centralContainer);              // Initializes the toolbar containing the Refresh button
    dashboard_ = new DashboardWidget(centralContainer);         // Initializes the area displaying overview metrics
    processTable_ = new ProcessTableWidget(centralContainer); // Initializes the table displaying the actual process list for Task 7

    mainLayout->addWidget(toolbar_, 0);      // Places the toolbar at the top with stretch = 0 (keeps a compact size)
    mainLayout->addWidget(dashboard_, 0);    // Places the overview metrics area in the middle with stretch = 0
    mainLayout->addWidget(processTable_, 1); // Places the process table at the bottom with stretch = 1 (takes the remaining space)
    centralContainer->setLayout(mainLayout); // Attaches the vertical layout to centralContainer
    setCentralWidget(centralContainer);      // Sets centralContainer as the central widget of QMainWindow

    // Initializes QThread and SocketWorker (no parent passed to worker_ so moveToThread() works correctly)
    workerThread_ = new QThread(this); // Creates the background thread manager object
    // Creates the worker pointing to the Unix Domain Socket path from the configuration (default /tmp/system_monitor.sock)
    worker_ = new SocketWorker(initialSettings.socketPath, nullptr);
    // Sets the refresh interval (ms) read from QSettings before starting the worker loop
    worker_->setRefreshInterval(initialSettings.refreshIntervalMs);
    // Moves the thread affinity of worker_ to workerThread_ so slots/loop run on the background thread
    worker_->moveToThread(workerThread_);

    // When workerThread_ starts -> automatically calls SocketWorker::process() on the worker thread
    connect(workerThread_, &QThread::started, worker_, &SocketWorker::process);

    // When worker_ emits statusUpdated -> safely pushes overview data to DashboardWidget::updateStatus on the GUI thread
    connect(worker_, &SocketWorker::statusUpdated, dashboard_, &DashboardWidget::updateStatus, Qt::QueuedConnection);

    // When worker_ emits processesUpdated -> pushes the actual process list to MainWindow::updateProcesses on the GUI thread (Task 7)
    connect(worker_, &SocketWorker::processesUpdated, this, &MainWindow::updateProcesses, Qt::QueuedConnection);

    // Receives error warnings from the worker (e.g., socket connection errors or background data query errors)
    connect(worker_, &SocketWorker::workerError, this, [](const QString& err) {
        // Prints a warning to the console for easier tracking during debugging
        qWarning() << "[Worker]" << err;
    });

    // Connects the Refresh button click event on TopToolbar to MainWindow's onRefreshClicked slot
    connect(toolbar_, &TopToolbar::refreshClicked, // When the Refresh button on TopToolbar is pressed
            this, &MainWindow::onRefreshClicked); // Calls the handler slot on MainWindow

    // If your TopToolbar has a Settings-opening signal (e.g., settingsClicked), connect it to onOpenSettings:
     connect(toolbar_, &TopToolbar::settingsClicked, this, &MainWindow::onOpenSettings);

    // Starts the background thread if autoConnect is enabled (or always start if you want to connect immediately)
    if (initialSettings.autoConnect) {
        workerThread_->start(); // Activates the background thread and the worker's signal/slot chain
    } else {
        qDebug() << "Auto-connect disabled in settings; press Refresh to start worker thread";
    }
}

// Destructor safely stops the background thread when the main window closes
MainWindow::~MainWindow() {
    // Step 1: set the running_ flag to false to exit the while loop in SocketWorker::process()
    if (worker_) {
        worker_->stop();
    }

    // Step 2: request the QThread event loop to terminate
    // Step 3: wait for the background thread to fully stop before MainWindow is destroyed
    if (workerThread_) {
        workerThread_->quit();
        workerThread_->wait();
    }
}

// Slot receiving the new process list from the background thread and pushing it to ProcessTableWidget on the GUI thread
void MainWindow::updateProcesses(const std::vector<ProcessInfo>& processes) {
    if (processTable_) { // Checks that the table pointer is valid before calling the update function
        processTable_->updateProcesses(processes); // Populates the table with the new process list
    }
}

// Slot handling when the user clicks the Refresh button on TopToolbar: triggers an immediate update on workerThread_
void MainWindow::onRefreshClicked() {
    qDebug() << "Refresh requested"; // Logs confirmation that the user just clicked Refresh

    // If autoConnect was previously off and workerThread_ is not running, start the background thread
    if (workerThread_ && !workerThread_->isRunning()) {
        workerThread_->start();
        return;
    }

    if (worker_ && workerThread_ && workerThread_->isRunning()) { // Ensures the worker and background thread are running
        QMetaObject::invokeMethod(worker_, "refreshNow", Qt::QueuedConnection); // Sends an asynchronous refresh request to the worker thread
    }
}

// Slot opening the SettingsDialog for the user to edit and save the configuration
void MainWindow::onOpenSettings() {
    SettingsDialog dialog(this); // Creates the Settings dialog attached to MainWindow

    // Connects the settingsApplied signal to immediately apply the theme and refresh interval when Save is clicked
    connect(&dialog, &SettingsDialog::settingsApplied,
            this, &MainWindow::onSettingsApplied);

    dialog.exec(); // Displays the dialog modally
}

// Slot applying the new configuration immediately after SettingsDialog saves it to QSettings
void MainWindow::onSettingsApplied(const AppSettings& newSettings) {
    // Immediately updates the theme on the main UI
    applyTheme(newSettings.theme);

    // Updates the new refresh interval for SocketWorker and wakes it up to apply immediately
    if (worker_) {
        worker_->setRefreshInterval(newSettings.refreshIntervalMs);
        if (workerThread_ && workerThread_->isRunning()) {
            QMetaObject::invokeMethod(worker_, "refreshNow", Qt::QueuedConnection);
        }
    }
}

// Example: fully synchronized MainWindow::applyTheme() update for the right-hand list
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