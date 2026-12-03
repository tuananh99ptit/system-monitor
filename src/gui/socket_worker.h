#pragma once

#include "monitor_data.h"           // Defines the SystemInfo struct shared between the data layer and the GUI
#include "process_table_widget.h"   // Defines the ProcessInfo struct for the process list displayed in the table
#include "socket_client.h"          // Reuses the SocketClient class built in previous tasks

#include <QObject>                  // Qt base class for objects using the signal/slot mechanism and moveToThread
#include <QString>                  // Standard Qt string type (used for the socket path and error messages)
#include <atomic>                   // Provides std::atomic to manage the running flag and refresh interval safely across threads
#include <vector>                   // Provides std::vector to pass the ProcessInfo list through signals

class SocketWorker : public QObject {
    // Enables Qt's Meta-Object system to compile the signal and slot declarations
    Q_OBJECT

public:
    // No default parent passed so the thread affinity can easily be changed via moveToThread()
    explicit SocketWorker(const QString& socketPath = QStringLiteral("/tmp/system_monitor.sock"), QObject* parent = nullptr);

    // Default destructor, explicitly overriding QObject's virtual destructor
    ~SocketWorker() override = default;

    // Updates the data refresh interval (milliseconds) from the user configuration
    void setRefreshInterval(int intervalMs);

public slots:
    // Loop running on the background thread (QThread) to periodically fetch and push new data
    void process();

    // Lowers the stop flag safely from another thread (e.g., when closing the application)
    void stop();

    // Requests an immediate data refresh when the user clicks Refresh
    void refreshNow();

signals:
    // Emits new overview metrics to the GUI thread via signal/slot
    void statusUpdated(const SystemInfo& info);

    // Emits the new actual process list to the GUI thread (Task 7)
    void processesUpdated(const std::vector<ProcessInfo>& processes);

    // Reports connection errors or errors during background execution
    void workerError(const QString& message);

private:
    QString socketPath_;                        // Path to the Unix Domain Socket of monitor_service
    std::atomic<bool> running_{false};          // Flag controlling the while loop in process(), thread-safe
    std::atomic<bool> refreshRequested_{false}; // Flag indicating the user just clicked Refresh to update early
    std::atomic<int> refreshIntervalMs_{1000};  // Data refresh interval (ms), default 1000ms, thread-safe
};