#pragma once
#include "monitor_data.h"    // Provides the SystemInfo struct and the thread-safe MonitorData class
#include "process_monitor.h" // Provides the ProcessInfo struct and the ProcessMonitor /proc scanner class
#include <QList>             // Required include in the header so monitor_adaptor.h recognizes QList<QVariantMap>
#include <QObject>
#include <QString>
#include <QVariantMap>       // Required include in the header so monitor_adaptor.h recognizes QVariantMap

class MonitorDBusService : public QObject
{
    Q_OBJECT
    // Declare the D-Bus Interface name matching the dbus/com.systemmonitor.Monitor.xml file
    Q_CLASSINFO("D-Bus Interface", "com.systemmonitor.Monitor")

public:
    static constexpr const char* kServiceName = "com.systemmonitor.Service";
    static constexpr const char* kObjectPath  = "/com/systemmonitor/Monitor";

    explicit MonitorDBusService(MonitorData& monitorData, QObject* parent = nullptr);
    ~MonitorDBusService() override;

    bool registerOnBus();
    void unregisterFromBus();

public slots:
    // Two methods matching the names and return types in the XML (replacing Ping() from Task 1)
    QVariantMap GetSystemInfo();
    QList<QVariantMap> GetProcessList();

private:
    // Internal helper functions packing C++ data into the D-Bus standard
    QVariantMap buildSystemInfoMap() const;
    QList<QVariantMap> buildProcessList() const;

    MonitorData& monitorData_;              // Reference to the data shared with MonitorWorker
    mutable ProcessMonitor processMonitor_; // Declared mutable because GetProcesses() is not a const function
    bool isRegistered_{false};
};