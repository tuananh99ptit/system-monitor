#include "main_window.h"                    // Declares the MainWindow class (main window inheriting from QMainWindow)
#include "dashboard_widget.h"               // Declares DashboardWidget for displaying system metrics (CPU, RAM, Disk, Process)
#include "socket_worker.h"                  // Declares SocketWorker running in the background to fetch socket data without blocking the UI
#include "top_toolbar.h"                    // Declares TopToolbar containing control buttons such as Refresh

#include <QDebug>                           // Used with qDebug() / qWarning() to print logs for tracing execution flow
#include <QMetaType>                        // Used with qRegisterMetaType<SystemInfo>() to pass data across threads via signal/slot
#include <QThread>                          // Manages the background workerThread_ separate from the main GUI thread
#include <QVBoxLayout>                      // Arranges child widgets vertically (TopToolbar above DashboardWidget)
#include <QWidget>                          // Provides the central widget (centralContainer) for QMainWindow

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    qRegisterMetaType<SystemInfo>("SystemInfo");            // Register the SystemInfo type with Qt to safely send it over a QueuedConnection

    resize(800, 600);                                       // Set initial window dimensions
    setWindowTitle("System Monitor");                       // Set window title

    auto* centralContainer = new QWidget(this);             // Central widget containing both the toolbar and dashboard
    auto* mainLayout = new QVBoxLayout(centralContainer);   // Vertical layout stacking TopToolbar above DashboardWidget

    toolbar_ = new TopToolbar(centralContainer);            // Initialize TopToolbar as a child of centralContainer
    dashboard_ = new DashboardWidget(centralContainer);     // Initialize DashboardWidget as a child of centralContainer

    mainLayout->addWidget(toolbar_, 0);                     // Place the toolbar at the top
    mainLayout->addWidget(dashboard_, 1);                   // Place the dashboard at the bottom
    centralContainer->setLayout(mainLayout);                // Set the layout for the container
    setCentralWidget(centralContainer);                     // Set the container as the central widget of QMainWindow

    // Initialize the QThread and SocketWorker (no parent passed to worker_ so moveToThread() works correctly)
    workerThread_ = new QThread(this);                      // Create the object that manages the background thread
    // Create the worker pointing to the Unix socket
    worker_ = new SocketWorker(QStringLiteral("/tmp/system_monitor.sock"), nullptr);
    // Create the worker pointing to the Unix socket    
    worker_->moveToThread(workerThread_); 

    // When workerThread_ starts running -> automatically invoke SocketWorker::process() on the worker thread
    connect(workerThread_, &QThread::started, worker_, &SocketWorker::process);

    // When worker_ emits statusUpdated -> push the data to DashboardWidget::updateStatus on the GUI thread safely
    connect(worker_, &SocketWorker::statusUpdated, dashboard_, &DashboardWidget::updateStatus, Qt::QueuedConnection);

    // Receive error notifications from the worker (e.g., socket connection or background runtime failures)
     connect(worker_, &SocketWorker::workerError, this, [](const QString& err) {
        // Print a warning to the console for easier debugging
        qWarning() << "[Worker]" <<err;
     });

    // Connect the Refresh button click on TopToolbar to MainWindow's onRefreshClicked slot
    connect(toolbar_, &TopToolbar::refreshClicked,          // When Refresh is clicked on TopToolbar
            this, &MainWindow::onRefreshClicked);           // Invoke the handler slot on MainWindow

    // Start the background thread and trigger the worker's signal/slot chain
    workerThread_->start();
}   

// Destructor cleans up the background thread safely when the main window is closed

MainWindow::~MainWindow() {
    // Step 1: set the running_ flag to false to exit the while loop in process()
    if(worker_) {
        worker_->stop();
    }

    // Step 2: ask the QThread event loop to terminate
    // Step 3: wait for the background thread to fully stop before MainWindow is destroyed
    if(workerThread_) {
        workerThread_->quit();
        workerThread_->wait();
    }
}

// Slot handling the user clicking the Refresh button on TopToolbar
void MainWindow::onRefreshClicked() {
    qDebug() << "Refresh requested";                        // Log to confirm the user clicked Refresh; data still updates automatically from the worker
}