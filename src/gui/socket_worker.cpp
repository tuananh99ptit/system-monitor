// src/gui/socket_worker.cpp
#include "socket_worker.h"      // Declares the SocketWorker class and its statusUpdated / processesUpdated / workerError signals

#include <algorithm>            // Provides std::max to clamp the valid refresh interval
#include <QThread>              // Uses QThread::msleep() to sleep briefly inside the background loop

SocketWorker::SocketWorker(const QString& socketPath, QObject* parent)
    : QObject(parent),
      socketPath_(socketPath) {} // Stores the socket path to create SocketClient on the correct worker thread

void SocketWorker::process() {
    // Sets the flag allowing the background loop to run on the worker thread
    running_.store(true);

    // Creates SocketClient on the worker thread to share a single socket connection for both status and processes
    SocketClient client(socketPath_);

    // Forwards the statusReceived signal from the client outward via SocketWorker::statusUpdated
    connect(&client, &SocketClient::statusReceived, this, &SocketWorker::statusUpdated);

    // Forwards the processesReceived signal from the client outward via SocketWorker::processesUpdated (Task 7)
    connect(&client, &SocketClient::processesReceived, this, &SocketWorker::processesUpdated);

    // Forwards error notifications from SocketClient outward to MainWindow
    connect(&client, &SocketClient::servicedError, this, &SocketWorker::workerError);

    // Attempts to connect to monitor_service; if it fails, keeps retrying inside the loop
    bool connected = client.connectToService();
    if (!connected && running_.load()) {
        emit workerError(QStringLiteral("Failed to connect to monitor service from worker thread"));
    }

    // Waits briefly for the first 200ms so UnixSocketClient completes its first data fetch before reading
    for (int i = 0; i < 4 && running_.load(); ++i) {
        QThread::msleep(50);
    }

    // Background loop: periodically pushes overview data and the actual process list to the UI
    while (running_.load()) {
        if (!connected && running_.load()) {
            connected = client.connectToService(); // Retries the connection if the previous attempt failed
        }

        if (connected && running_.load()) {
            client.requestStatus();    // Pushes the latest overview data (CPU, Memory, Disk, Process)
            client.requestProcesses(); // Pushes the latest actual process list (PID, NAME, STATE)
        }

        // Reads the current refresh interval (milliseconds) and splits it into steps of at most 100ms
        // so that stop() or refreshNow() respond promptly without waiting for the full long interval
        const int intervalMs = std::max(100, refreshIntervalMs_.load());
        int elapsedMs = 0;
        while (elapsedMs < intervalMs && running_.load()) {
            // If an immediate Refresh request arrives, exit the wait loop to update at once
            if (refreshRequested_.exchange(false)) {
                break;
            }

            const int stepMs = std::min(100, intervalMs - elapsedMs);
            QThread::msleep(static_cast<unsigned long>(stepMs));
            elapsedMs += stepMs;
        }
    }

    // Disconnects / stops the client cleanly before exiting process()
    client.disconnectFromService();
}

void SocketWorker::stop() {
    running_.store(false); // Lowers the running flag safely across threads
}

void SocketWorker::refreshNow() {
    refreshRequested_.store(true); // Marks an immediate refresh request (thread-safe)
}

void SocketWorker::setRefreshInterval(int intervalMs) {
    // Ensures a minimum interval of 100ms to avoid a dense polling loop that wastes CPU
    refreshIntervalMs_.store(std::max(100, intervalMs));
}