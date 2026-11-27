// src/gui/socket_worker.cpp
#include "socket_worker.h" // Declares the SocketWorker class and the statusUpdated / processesUpdated / workerError signals

#include <QThread> // Use QThread::msleep() to sleep for short intervals in the background loop

SocketWorker::SocketWorker(const QString& socketPath, QObject* parent)
    : QObject(parent)
    , socketPath_(socketPath) {} // Store the socket path to create SocketClient on the correct worker thread

void SocketWorker::process() {
    // Set the flag to allow the loop to run on the worker thread
    running_.store(true);

    // Create SocketClient on the worker thread to share a single socket connection for both status and processes
    SocketClient client(socketPath_);

    // Forward the statusReceived signal -> SocketWorker's statusUpdated
    connect(&client, &SocketClient::statusReceived, this, &SocketWorker::statusUpdated);

    // Forward the processesReceived signal -> SocketWorker's processesUpdated (Task 7)
    connect(&client, &SocketClient::processesReceived, this, &SocketWorker::processesUpdated);

    // Forward error messages from SocketClient outward to MainWindow
    connect(&client, &SocketClient::servicedError, this, &SocketWorker::workerError);

    // Connect to monitor_service; if not connected, retry in the loop
    bool connected = client.connectToService();
    if (!connected && running_.load()) {
        emit workerError(QStringLiteral("Failed to connect to monitor service from worker thread"));
    }

    // Wait briefly for the first 200ms so UnixSocketClient can complete its first data fetch before the first read
    for (int i = 0; i < 4 && running_.load(); ++i) {
        QThread::msleep(50);
    }

    // Background loop: periodically push the overall data and the real process list to the UI
    while (running_.load()) {
        if (!connected && running_.load()) {
            connected = client.connectToService(); // Retry connecting if it failed previously
        }

        if (connected && running_.load()) {
            client.requestStatus();    // Push the latest overall data (CPU, Memory, Disk, Process)
            client.requestProcesses(); // Push the latest real process list (PID, NAME, STATE)
        }

        // Sleep for 1 second (split into 10 x 100ms intervals) so stop() responds quickly when the window is closed
        for (int i = 0; i < 10 && running_.load(); ++i) {

            // If a Refresh request is pending, break the sleep to update immediately
            if(refreshRequested_.exchange(false)) {
                break;
            }
            QThread::msleep(100);
        }
    }

    // Cleanly disconnect / stop the client before exiting process()
    client.disconnectFromService();
}

void SocketWorker::stop() {
    running_.store(false); // Lower the running flag safely across threads
}

void SocketWorker::refreshNow() {
    refreshRequested_.store(true); // Mark an immediate refresh request (thread-safe)
}