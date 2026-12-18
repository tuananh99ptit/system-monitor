#include "dbus_signal_client.h"
#include "monitor_proxy.h"

#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDebug>


DBusSignalClient::DBusSignalClient(QObject* parent)
    : QObject(parent)
{
    // Register the QList<QVariantMap> type (aa{sv}) before creating the Proxy
    qDBusRegisterMetaType<QList<QVariantMap>>();

    // Create the Proxy object connecting to Service A on the Session Bus
    proxy_ = new ComSystemmonitorMonitorInterface(
        QString::fromLatin1(kServiceName),
        QString::fromLatin1(kObjectPath),
        QDBusConnection::sessionBus(),
        this
    );

    // Monitor Service A's on/off status on the Session Bus
    serviceWatcher_ = new QDBusServiceWatcher(
        QString::fromLatin1(kServiceName),
        QDBusConnection::sessionBus(),
        QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration,
        this
    );

    // Automatically fetch data as soon as Service A starts or restarts
    connect(serviceWatcher_, &QDBusServiceWatcher::serviceRegistered, this,
            [this](const QString& serviceName) {
                qInfo() << "[DBusSignalClient] Service registered:" << serviceName;
                if (isSubscribed_) {
                    SetRefreshInterval(desiredIntervalMs_); // Re-sync the interval from Settings if Service A just restarted
                    refreshNow();                           // Fetch new data immediately
                }
            });

    // Emit a mild warning when Service A shuts down, keeping the GUI from freezing
    connect(serviceWatcher_, &QDBusServiceWatcher::serviceUnregistered, this,
            [this](const QString& serviceName) {
                emit errorOccurred(QStringLiteral("D-Bus service stopped: %1").arg(serviceName));
            });
}

DBusSignalClient::~DBusSignalClient()
{
    unsubscribe();
}

void DBusSignalClient::subscribe()
{
    if (isSubscribed_ || !proxy_) {
        return;
    }

    // Register to receive the 2 D-Bus Signals from Service A
    connect(proxy_, &ComSystemmonitorMonitorInterface::SystemStatsUpdated,
            this, &DBusSignalClient::onSystemStatsUpdated);

    connect(proxy_, &ComSystemmonitorMonitorInterface::ProcessListUpdated,
            this, &DBusSignalClient::onProcessListUpdated);

    isSubscribed_ = true;
    qInfo() << "[DBusSignalClient] Subscribed to D-Bus signals on" << kObjectPath;

    // Fetch data once right at startup so the UI has data immediately
    refreshNow();
}

void DBusSignalClient::unsubscribe()
{
    if (!isSubscribed_ || !proxy_) {
        return;
    }

    disconnect(proxy_, &ComSystemmonitorMonitorInterface::SystemStatsUpdated,
               this, &DBusSignalClient::onSystemStatsUpdated);
    disconnect(proxy_, &ComSystemmonitorMonitorInterface::ProcessListUpdated,
               this, &DBusSignalClient::onProcessListUpdated);

    isSubscribed_ = false;
    qInfo() << "[DBusSignalClient] Unsubscribed from D-Bus signals";
}

bool DBusSignalClient::isSubscribed() const
{
    return isSubscribed_;
}

void DBusSignalClient::refreshNow()
{
    if (!proxy_ || !QDBusConnection::sessionBus().isConnected()) {
        emit errorOccurred(QStringLiteral("D-Bus Service com.systemmonitor.Service is unavailable"));
        return;
    }

    // Send an asynchronous request to get SystemInfo
    auto* sysWatcher = new QDBusPendingCallWatcher(proxy_->GetSystemInfo(), this);
    connect(sysWatcher, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher* call) {
                QDBusPendingReply<QVariantMap> reply = *call;
                if (reply.isValid()) {
                    emit systemInfoReceived(parseSystemInfo(reply.value()));
                } else {
                    emit errorOccurred(reply.error().message());
                }
                call->deleteLater();
            });

    // Send an asynchronous request to get the ProcessList
    auto* procWatcher = new QDBusPendingCallWatcher(proxy_->GetProcessList(), this);
    connect(procWatcher, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher* call) {
                QDBusPendingReply<QList<QVariantMap>> reply = *call;
                if (reply.isValid()) {
                    emit processListReceived(parseProcessList(reply.value()));
                } else {
                    emit errorOccurred(reply.error().message());
                }
                call->deleteLater();
            });
}

void DBusSignalClient::onSystemStatsUpdated(const QVariantMap& stats)
{
    emit systemInfoReceived(parseSystemInfo(stats));
}

void DBusSignalClient::onProcessListUpdated(const QList<QVariantMap>& rawList)
{
    emit processListReceived(parseProcessList(rawList));
}

SystemInfo DBusSignalClient::parseSystemInfo(const QVariantMap& map) const
{
    SystemInfo info;
    info.cpuUsage     = map.value(QStringLiteral("cpuUsage")).toDouble();
    info.memoryUsage  = map.value(QStringLiteral("memoryUsage")).toDouble();
    info.diskUsage    = map.value(QStringLiteral("diskUsage")).toDouble();
    info.processCount = map.value(QStringLiteral("processCount")).toInt();
    return info;
}

std::vector<ProcessInfo> DBusSignalClient::parseProcessList(const QList<QVariantMap>& raw) const
{
    std::vector<ProcessInfo> processes;
    processes.reserve(static_cast<size_t>(raw.size()));

    for (const QVariantMap& item : raw) {
        ProcessInfo proc;
        proc.pid   = item.value(QStringLiteral("pid")).toInt();
        proc.name  = item.value(QStringLiteral("name")).toString().toStdString();
        proc.state = item.value(QStringLiteral("state")).toString().toStdString();
        processes.push_back(std::move(proc));
    }
    return processes;
}

// [New] Send the new interval to Service A and print an update message to the Client terminal
void DBusSignalClient::SetRefreshInterval(int intervalMs)
{
    desiredIntervalMs_ = intervalMs;                      // Store the new interval level the user just selected

    // Print a message immediately on the Client's terminal (monitor_gui)
    qInfo() << "[DBusSignalClient] Updating refresh interval to" << desiredIntervalMs_ << "ms...";

    if (!proxy_ || !QDBusConnection::sessionBus().isConnected()) {                  // If Service A isn't running, just store the value and emit a mild warning
        emit errorOccurred(QStringLiteral("Cannot update interval: D-Bus Service is unavailable"));
        return;
    }

    const int appliedMs = desiredIntervalMs_;             // Copy the value to capture in the lambda below
    QDBusPendingCall pendingCall = proxy_->SetRefreshInterval(appliedMs); // Send the command asynchronously down to Service A
    auto* watcher = new QDBusPendingCallWatcher(pendingCall, this);       // Monitor the confirmation reply from Service A

    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, appliedMs](QDBusPendingCallWatcher* call) {
                QDBusPendingReply<> reply = *call;        // Unpack the response message (void type)
                if (reply.isValid()) {                    // If Service A received and changed the timer successfully
                    qInfo() << "[DBusSignalClient] Confirmed: refresh interval updated to" << appliedMs << "ms";
                } else {                                  // If the D-Bus call encountered an error
                    emit errorOccurred(reply.error().message());
                }
                call->deleteLater();                      // Free the Watcher's memory
            });
}