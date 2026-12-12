#pragma once

#include "monitor_data.h"         // Defines the SystemInfo struct
#include "process_table_widget.h" // Defines the GUI's ProcessInfo struct
#include <QList>
#include <QObject>
#include <QString>
#include <QVariantMap>
#include <vector>

class ComSystemmonitorMonitorInterface;
class QDBusServiceWatcher;

class DBusSignalClient : public QObject
{
    Q_OBJECT

public:
    static constexpr const char* kServiceName = "com.systemmonitor.Service";
    static constexpr const char* kObjectPath  = "/com/systemmonitor/Monitor";

    explicit DBusSignalClient(QObject* parent = nullptr);
    ~DBusSignalClient() override;

    void subscribe();          // Register to listen for D-Bus Signals from Service A
    void unsubscribe();        // Disconnect from listening to D-Bus Signals
    bool isSubscribed() const; // Return whether subscribed or not
    void SetRefreshInterval(int intervalMs); // Send the new interval down to Service A and print a message to the Client terminal


public slots:
    void refreshNow();         // Fetch data asynchronously once, immediately

signals:
    void systemInfoReceived(const SystemInfo& info);
    void processListReceived(const std::vector<ProcessInfo>& processes);
    void errorOccurred(const QString& errorMessage);

private slots:
    void onSystemStatsUpdated(const QVariantMap& stats);
    void onProcessListUpdated(const QList<QVariantMap>& rawList);

private:
    SystemInfo parseSystemInfo(const QVariantMap& map) const;
    std::vector<ProcessInfo> parseProcessList(const QList<QVariantMap>& raw) const;

    ComSystemmonitorMonitorInterface* proxy_{nullptr};
    QDBusServiceWatcher* serviceWatcher_{nullptr};
    bool isSubscribed_{false};
    int desiredIntervalMs_{1000};
};