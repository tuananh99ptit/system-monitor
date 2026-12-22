#pragma once

#include "monitor_data.h"         // Defines the SystemInfo struct (cpuUsage, memoryUsage, diskUsage, processCount)
#include "process_table_widget.h" // Defines the GUI's ProcessInfo struct (pid, name, state)

#include <QList>
#include <QObject>
#include <QString>
#include <QTimer>       // [NEW - Task 7 Hybrid] Dedicated timer to asynchronously pull the process table (Approach 1)
#include <QVariantMap>
#include <vector>

class ComSystemmonitorMonitorInterface; // Proxy class auto-generated from dbus/com.systemmonitor.Monitor.xml
class QDBusServiceWatcher;              // Watches start/stop events of monitor_service on the Session Bus

// [CHANGE - Task 7 Hybrid] Rename class DBusSignalClient -> DBusMonitorClient (combines Push + Async Pull)
class DBusMonitorClient : public QObject
{
    Q_OBJECT

public:
    static constexpr const char* kServiceName = "com.systemmonitor.Service";
    static constexpr const char* kObjectPath  = "/com/systemmonitor/Monitor";

    explicit DBusMonitorClient(QObject* parent = nullptr);
    ~DBusMonitorClient() override;

    void subscribe();          // Subscribe to the SystemInfoUpdated signal + start the timer that pulls GetProcessList()
    void unsubscribe();        // Stop listening to the signal and stop the process table pull timer
    bool isSubscribed() const; // Returns whether it is currently listening or not

    // [NEW - Task 7 Hybrid] Only store the initial interval from QSettings, don't send D-Bus yet
    // (keeps autoConnect=false from auto-starting the service)
    void setInitialInterval(int intervalMs);

    // Update the signal emission interval down to Service A and also adjust the process table pull cadence
    void SetRefreshInterval(int intervalMs);

public slots:
    void refreshNow();         // Asynchronously call both GetSystemInfo() and GetProcessList() immediately
    void fetchSystemInfo();    // [NEW - Task 7 Hybrid] Separate function to call async GetSystemInfo()
    void fetchProcessList();   // [NEW - Task 7 Hybrid] Separate function to call async GetProcessList() (with overlap protection)

signals:
    void systemInfoReceived(const SystemInfo& info);
    void processListReceived(const std::vector<ProcessInfo>& processes);
    void errorOccurred(const QString& errorMessage);

private slots:
    // [CHANGE - Task 7 Hybrid] Changed from onSystemStatsUpdated(stats) -> onSystemInfoUpdated(info)
    void onSystemInfoUpdated(const QVariantMap& info);

    // [REMOVED - Task 7 Hybrid]
    // Delete: void onProcessListUpdated(const QList<QVariantMap>& rawList);
    // Reason: The process table no longer receives data via a D-Bus Signal;
    // it has been switched to fetchProcessList().

private:
    SystemInfo parseSystemInfo(const QVariantMap& map) const;
    std::vector<ProcessInfo> parseProcessList(const QList<QVariantMap>& raw) const;

    ComSystemmonitorMonitorInterface* proxy_{nullptr};
    QDBusServiceWatcher* serviceWatcher_{nullptr};

    // [NEW - Task 7 Hybrid] Dedicated timer to pull the process list (minimum 2000ms)
    QTimer* processPollTimer_{nullptr};

    bool isSubscribed_{false};

    // [NEW - Task 7 Hybrid] Flag to prevent overlapping GetProcessList() calls while the previous one hasn't returned
    bool processFetchInFlight_{false};

    // [NEW - Task 7 Hybrid] Flag marking that a SetRefreshInterval() call is pending a response from Service A
    bool intervalCallInFlight_{false};

    int desiredIntervalMs_{1000};     // Interval the user wants (for the SystemInfoUpdated signal)
    int appliedIntervalMs_{-1};       // [NEW] Interval confirmed by Service A (-1 = not synced yet / just lost connection)
    int processPollIntervalMs_{2000}; // [NEW] Pull interval for GetProcessList() (>= 2000ms)
};