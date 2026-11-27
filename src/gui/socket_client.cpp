// src/gui/socket_client.cpp
#include "socket_client.h" // Declares the SocketClient class and the statusReceived / processesReceived / servicedError signals
#include <vector>          // Provides std::vector for the process list

// Initialize UnixSocketClient with the socket path and the ClientData shared memory
SocketClient::SocketClient(const QString& socketPath, QObject* parent)
    : QObject(parent), client_(clientData_, socketPath.toStdString()) {}

SocketClient::~SocketClient() {
    // Ensure the UnixSocketClient background thread is stopped before SocketClient is destroyed
    disconnectFromService();
}

bool SocketClient::connectToService() {
    // Avoid starting twice if the client is already running
    if (client_.isRunning()) {
        return true;
    }

    // Start the connection thread to Monitor Service and receive background data
    const bool check_ok = client_.start();
    if (!check_ok) {
        emit servicedError(QStringLiteral("Cannot start IPC client to Monitor Service"));
    }
    return check_ok;
}

void SocketClient::disconnectFromService() {
    // Only stop if the client is active
    if (client_.isRunning()) {
        client_.stop();
    }
}

void SocketClient::requestStatus() {
    // Check whether the first overall data frame has been received from the service
    if (!clientData_.hasData()) {
        emit servicedError(QStringLiteral("No data received from Monitor Service yet"));
        return;
    }

    // Get a snapshot of the latest overall data from ClientData and emit the signal
    const SystemInfo info = clientData_.Get();
    emit statusReceived(info);
}

void SocketClient::requestProcesses() {
    // Check whether the process list has been received from the service
    if (!clientData_.hasProcesses()) {
        return; // No data yet in the first few hundred ms; skip and wait for the next cycle
    }

    // Convert the ipc::ProcessEntry list to std::vector<ProcessInfo> for the GUI layer
    const std::vector<ipc::ProcessEntry> rawList = clientData_.getProcesses();
    std::vector<ProcessInfo> guiList;
    guiList.reserve(rawList.size());
    for (const auto& entry : rawList) {
        guiList.push_back(ProcessInfo{entry.pid, entry.name, entry.state});
    }

    // Emit the latest process list outward to SocketWorker -> MainWindow
    emit processesReceived(guiList);
}