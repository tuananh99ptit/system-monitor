#pragma once // Ensures this header file is included only once per translation unit

#include "monitor_data.h"         // Defines the SystemInfo struct shared between the data layer and the GUI
#include "process_table_widget.h" // Defines the ProcessInfo struct for the process list displayed in the table
#include "socket_client.h"        // Reuses the SocketClient class built in previous tasks

#include <QObject> // Qt's foundational class for objects using the signals/slots mechanism and moveToThread
#include <QString> // Qt's standard string type (used for the socket path and error messages)
#include <atomic>  // Provides std::atomic<bool> for a thread-safe run flag
#include <vector>  // Provides std::vector for passing the ProcessInfo list via signal

class SocketWorker : public QObject {
    Q_OBJECT // Enable Qt's Meta-Object system to compile the signals and slots declarations

public:
    // Do not pass a default parent so the object can easily have its thread affinity changed via moveToThread()
    explicit SocketWorker(const QString& socketPath = QStringLiteral("/tmp/system_monitor.sock"),
                          QObject* parent = nullptr);

    ~SocketWorker() override = default;     // Default destructor, explicitly overriding QObject's virtual destructor

public slots:
    void process(); // Loop running on the background thread (QThread) to periodically fetch and push updated data
    void stop();    // Set the stop flag safely from another thread (e.g., when closing the application)
    void refreshNow(); // Request an immediate data refresh when the user presses Refresh

signals:
    void statusUpdated(const SystemInfo& info);                       // Emit new overall metrics to the GUI thread via signal/slot
    void processesUpdated(const std::vector<ProcessInfo>& processes); // Emit the new real process list to the GUI thread (Task 7)
    void workerError(const QString& message);                         // Report connection errors or errors during background execution

private:
    QString socketPath_;                        // Path to the monitor_service Unix Domain Socket
    std::atomic<bool> running_{false};          // Flag controlling the while loop in process(), thread-safe
    std::atomic<bool> refreshRequested_{false}; // Flag indicating the user just pressed Refresh to refresh early
};