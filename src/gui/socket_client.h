#pragma once // Prevent this header from being included multiple times in the same translation unit

#include "client_data.h"        // Stores and reads overall data (SystemInfo) and process list (ProcessEntry) in a thread-safe manner
#include "monitor_data.h"       // Defines the SystemInfo struct for system metrics
#include "process_table_widget.h" // Defines the ProcessInfo struct for the process list at the GUI layer
#include "unix_socket_client.h" // Low-level client class communicating via Unix Domain Socket with monitor_service

#include <QObject> // Qt's base class supporting the signals/slots mechanism and the Meta-Object system
#include <QString> // Qt's standard string type (used for the socket path and error messages)
#include <vector>  // Provides std::vector for passing the ProcessInfo list via signal

class SocketClient : public QObject {
    // Enable Qt's Meta-Object system to use the signals and slots mechanism
    Q_OBJECT

public:
    // Initialize the IPC wrapper bound to a parent QObject (defaults to /tmp/system_monitor.sock)
    explicit SocketClient(const QString& socketPath = QStringLiteral("/tmp/system_monitor.sock"), QObject* parent = nullptr);

    // Safely stop the socket thread before destroying the wrapper, following RAII
    ~SocketClient() override;

    // Start the connection / background thread to Monitor Service via Unix socket
    bool connectToService();

    // Disconnect and stop the UnixSocketClient worker
    void disconnectFromService();

    // Read the latest overall data from ClientData and emit the statusReceived signal
    void requestStatus();

    // Read the latest process list from ClientData and emit the processesReceived signal (Task 7)
    void requestProcesses();

signals:
    // Emit SystemInfo data to DashboardWidget / SocketWorker
    void statusReceived(const SystemInfo& info);

    // Emit the latest real process list to SocketWorker / MainWindow (Task 7)
    void processesReceived(const std::vector<ProcessInfo>& processes);

    // Emit an error or status message when no data is available yet / on connection errors
    void servicedError(const QString& message);

private:
    // Thread-safe client-side data storage area
    ClientData clientData_;

    // Low-level socket client object handling background IPC communication
    UnixSocketClient client_;
};