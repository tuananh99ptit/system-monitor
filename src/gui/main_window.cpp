#include "main_window.h"          // Declares the MainWindow class (the main window inheriting from QMainWindow)
#include "dashboard_widget.h"     // Declares DashboardWidget to display overall metrics (CPU, RAM, Disk, Process)
#include "process_table_widget.h" // Declares ProcessTableWidget to display the real process table (PID, NAME, STATE) for Task 7
#include "socket_worker.h"        // Declares SocketWorker running in the background to fetch data via socket without blocking the UI
#include "top_toolbar.h"          // Declares TopToolbar containing control buttons such as Refresh

#include <QDebug>      // Use qDebug() / qWarning() to print logs for tracing execution flow and debugging
#include <QMetaObject> // Use QMetaObject::invokeMethod() to safely call slots on workerThread_ from the GUI thread
#include <QMetaType>   // Use qRegisterMetaType() to safely pass data types across threads via signal/slot
#include <QThread>     // Manages the background thread workerThread_ separate from the main GUI thread
#include <QVBoxLayout> // Arranges child widgets vertically (Toolbar -> Dashboard -> ProcessTable)
#include <QWidget>     // Provides the central widget (centralContainer) for QMainWindow
#include <vector>      // Provides std::vector for the ProcessInfo list

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) { // Call the base class QMainWindow constructor and assign the parent widget if any
    qRegisterMetaType<SystemInfo>("SystemInfo"); // Register SystemInfo to safely pass it via QueuedConnection
    qRegisterMetaType<std::vector<ProcessInfo>>("std::vector<ProcessInfo>"); // Register the ProcessInfo list for cross-thread signal/slot (Task 7)

    resize(800, 600);                 // Set the initial size of the main window (800x600 px)
    setWindowTitle("System Monitor"); // Set the title displayed on the window title bar

    auto* centralContainer = new QWidget(this);           // Create the central widget owned by MainWindow
    auto* mainLayout = new QVBoxLayout(centralContainer); // Create a vertical layout stacking components from top to bottom

    toolbar_ = new TopToolbar(centralContainer);              // Initialize the toolbar containing the Refresh button
    dashboard_ = new DashboardWidget(centralContainer);         // Initialize the area displaying overall metrics
    processTable_ = new ProcessTableWidget(centralContainer); // Initialize the table displaying the real process list for Task 7

    mainLayout->addWidget(toolbar_, 0);      // Place the toolbar at the top with stretch = 0 (keep a compact size)
    mainLayout->addWidget(dashboard_, 0);    // Place the overall metrics area in the middle with stretch = 0
    mainLayout->addWidget(processTable_, 1); // Place the process table at the bottom with stretch = 1 (take up the remaining space)
    centralContainer->setLayout(mainLayout); // Attach the vertical layout to centralContainer
    setCentralWidget(centralContainer);      // Set centralContainer as the central widget of QMainWindow

    // Initialize QThread and SocketWorker (do not pass a parent to worker_ so moveToThread() works correctly)
    workerThread_ = new QThread(this); // Create the background thread manager object
    // Create the worker pointing to the monitor_service Unix Domain Socket path
    worker_ = new SocketWorker(QStringLiteral("/tmp/system_monitor.sock"), nullptr);
    // Move the thread affinity of worker_ to workerThread_ so all its slots/loop run on the background thread
    worker_->moveToThread(workerThread_);

    // When workerThread_ starts running -> automatically call SocketWorker::process() on the worker thread
    connect(workerThread_, &QThread::started, worker_, &SocketWorker::process);

    // When worker_ emits statusUpdated -> safely push the overall data to DashboardWidget::updateStatus on the GUI thread
    connect(worker_, &SocketWorker::statusUpdated, dashboard_, &DashboardWidget::updateStatus, Qt::QueuedConnection);

    // When worker_ emits processesUpdated -> push the real process list to MainWindow::updateProcesses on the GUI thread (Task 7)
    connect(worker_, &SocketWorker::processesUpdated, this, &MainWindow::updateProcesses, Qt::QueuedConnection);

    // Receive error warnings from the worker (e.g., socket connection errors or background data query errors)
    connect(worker_, &SocketWorker::workerError, this, [](const QString& err) {
        // Print a warning to the console for easier tracking during debugging
        qWarning() << "[Worker]" << err;
    });

    // Connect the Refresh button click event on TopToolbar to MainWindow's onRefreshClicked slot
    connect(toolbar_, &TopToolbar::refreshClicked, // When the Refresh button on TopToolbar is pressed
            this, &MainWindow::onRefreshClicked); // Call the handling slot on MainWindow

    // Start the background thread and activate the worker's signal/slot chain
    workerThread_->start();
}

// Destructor stops the background thread safely when the main window is closed
MainWindow::~MainWindow() {
    // Step 1: set the running_ flag = false to exit the while loop in SocketWorker::process()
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

// Slot receives the new process list from the background thread and pushes it to ProcessTableWidget on the GUI thread
void MainWindow::updateProcesses(const std::vector<ProcessInfo>& processes) {
    if (processTable_) { // Check that the table pointer is valid before calling the update method
        processTable_->updateProcesses(processes); // Populate the new process list into the QTableWidget
    }
}

// Slot handles when the user presses the Refresh button on TopToolbar: triggers an immediate update on workerThread_
void MainWindow::onRefreshClicked() {
    qDebug() << "Refresh requested"; // Print a log confirming the user just pressed Refresh
    if (worker_ && workerThread_ && workerThread_->isRunning()) { // Ensure the worker and background thread are running
        QMetaObject::invokeMethod(worker_, "refreshNow", Qt::QueuedConnection); // Send an asynchronous refresh request to the worker thread
    }
}