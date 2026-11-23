#pragma once

#include "monitor_data.h"               // Defines the SystemInfo struct shared between IPC and the GUI
#include "socket_client.h"              // Reuses the SocketClient wrapper built in Task 4 & Task 5

#include <QObject>
#include <QString>
#include <atomic>                       // Uses std::atomic<bool> to stop the loop safely across threads

class SocketWorker : public QObject {
    Q_OBJECT                            // Enables the Meta-Object system to declare signals and slots

public: 
    explicit SocketWorker(const QString& socketPath = QStringLiteral("/tmp/system_monitor.sock"),
                          QObject* parent = nullptr);       // No parent widget so moveToThread works easily
    
    ~SocketWorker() override = default;                     // Releases resources when the object is destroyed

public slots:
    void process();                                         // Loop running on the worker thread to fetch and push periodic updates
    void stop();                                            // Sets the stop flag from another thread safely

signals:
    void statusUpdated(const SystemInfo& info);             // Emits new data to the GUI thread via signal/slot
    void workerError(const QString& message);               // Reports connection errors or errors during background execution

private:
    QString socketPath_;                                    // Path to the Unix domain socket for monitor_service
    std::atomic<bool> running_{false};                      // Control flag for the while loop in process()
};