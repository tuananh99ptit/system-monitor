#include "socket_worker.h"

#include <QThread>          // Used with QThread::msleep / QThread::sleep inside the worker thread

SocketWorker::SocketWorker(const QString& socketPath, QObject* parent) : QObject(parent), socketPath_(socketPath) {}  // Store the socket path to create SocketClient inside the worker thread

void SocketWorker::process() {
    // Enable the worker loop running flag
    running_.store(true);

    // Create SocketClient inside process() so its thread affinity belongs to the worker thread
    SocketClient client(socketPath_);

    // Forward the statusReceived signal from SocketClient to SocketWorker's statusUpdated
    connect(&client, &SocketClient::statusReceived, this, &SocketWorker::statusUpdated);

    // Forward error notifications if any
    connect(&client, &SocketClient::servicedError, this, &SocketWorker::workerError);

    // Attempt to connect to monitor_service
    if(!client.connectToService()) {
        emit workerError(QStringLiteral("Failed to connect to monitor service from worker thread"));
    }

    // Background loop: periodically request fresh data without touching UI widgets directly
    while(running_.load()) {
        // Read the latest data from ClientData and emit statusReceived -> statusUpdated
        client.requestStatus(); 

        // Sleep in short slices (e.g., 10 x 100ms = 1s) so stop() commands are handled faster
        for (int i = 0; i < 10 && running_.load(); ++i) {
            QThread::msleep(100);
        }
    }

    // Cleanly disconnect / stop the client before exiting process()
    client.disconnectFromService();
}

void SocketWorker::stop() {
    running_.store(false);
}