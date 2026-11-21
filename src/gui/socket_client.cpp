#include "socket_client.h"

// Initialize UnixSocketClient with the socket path and shared ClientData
SocketClient::SocketClient(const QString& socketPath, QObject* parent)
    : QObject(parent), client_(clientData_, socketPath.toStdString()) {}

SocketClient::~SocketClient() {
    // Ensure the background thread is stopped before destroying the object
    disconnectFromService();
}

bool SocketClient::connectToService() {
    // Avoid duplicate startups if already running
    if (client_.isRunning()) {
        return true;
    }

    // Start connecting to the Monitor Service and receiving background data
    const bool check_ok = client_.start();
    if (!check_ok) {
        // Report error if startup fails
        emit servicedError(QStringLiteral("Cannot start IPC client to Monitor Service"));
    }
    return check_ok;
}

void SocketClient::disconnectFromService() {
    // Only stop if the client is currently running
    if (client_.isRunning()) {
        // Safely stop the background thread and close the socket
        client_.stop();
    }
}

void SocketClient::requestStatus() {
    // Check whether any data has been received from the service yet
    if (!clientData_.hasData()) {
        // Report that no real data is available yet
        emit servicedError(QStringLiteral("No data received from Monitor Service yet"));
        return;
    }

    // Retrieve a snapshot copy of the real system metrics from ClientData
    const SystemInfo info = clientData_.Get();
    emit statusReceived(info);
}
