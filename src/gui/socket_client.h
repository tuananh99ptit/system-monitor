#pragma once

#include "client_data.h"
#include "monitor_data.h"
#include "unix_socket_client.h"

#include <QObject>
#include <QString>

class SocketClient : public QObject {
    // Enable Meta-Object system to use signals and slot connections
    Q_OBJECT;

public:
    // Initialize the IPC wrapper attached to the QObject parent
    explicit SocketClient(const QString& socketPath = QStringLiteral("/tmp/system_monitor.sock"), QObject* parent = nullptr);

    // Safely stop the socket thread when destroying the wrapper
    ~SocketClient() override;

    // Start the connection / worker thread to the Monitor Service via Unix socket
    bool connectToService();

    // Disconnect and stop the UnixSocketClient worker
    void disconnectFromService();

    // Read the latest real data from ClientData and emit the statusReceived signal
    void requestStatus();

signals:
    // Emit SystemInfo data to DashboardWidget
    void statusReceived(const SystemInfo& info);

    // Emit error/status messages when no data is available yet
    void servicedError(const QString& message);

private:
    // Thread-safe data container for the IPC client side
    ClientData clientData_;

    // Low-level socket client object handling IPC communication
    UnixSocketClient client_;
};
