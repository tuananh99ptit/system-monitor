#include "dbus_monitor_client.h"
#include "monitor_proxy.h" // New proxy generated from XML (only 3 Methods + 1 Signal SystemInfoUpdated remain)

#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDebug>
#include <QtGlobal> // [NEW] Use qMax()
#include <utility>  // [NEW] Use std::move()

DBusMonitorClient::DBusMonitorClient(QObject* parent)
    : QObject(parent)
    , processPollTimer_(new QTimer(this)) // [NEW - Task 7 Hybrid] Qt automatically frees the timer when the Client is destroyed
{
    // Still REQUIRED to register the QList<QVariantMap> (aa{sv}) type because the GetProcessList() Method still returns this type
    qDBusRegisterMetaType<QList<QVariantMap>>();

    // Create the Proxy object connecting to Service A on the Session Bus
    proxy_ = new ComSystemmonitorMonitorInterface(
        QString::fromLatin1(kServiceName),
        QString::fromLatin1(kObjectPath),
        QDBusConnection::sessionBus(),
        this
    );

    // [NEW - Task 7 Hybrid] Configure the periodic process table pull timer (Approach 1 - Async Pull)
    processPollTimer_->setSingleShot(false);
    connect(processPollTimer_, &QTimer::timeout,
            this, &DBusMonitorClient::fetchProcessList);

    // Watch the start/stop state of Service A on the Session Bus
    serviceWatcher_ = new QDBusServiceWatcher(
        QString::fromLatin1(kServiceName),
        QDBusConnection::sessionBus(),
        QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration,
        this
    );

    // [CHANGE - Task 7 Hybrid] Only re-sync when Service A truly restarts after a failure,
    // to avoid sending duplicate SetRefreshInterval & refreshNow right after subscribe() just triggered a cold start.
    connect(serviceWatcher_, &QDBusServiceWatcher::serviceRegistered, this,
            [this](const QString& serviceName) {
                qInfo() << "[DBusMonitorClient] Service registered:" << serviceName;
                if (!isSubscribed_) {
                    return;
                }
                if (!intervalCallInFlight_ && appliedIntervalMs_ != desiredIntervalMs_) {
                    SetRefreshInterval(desiredIntervalMs_);
                }
                if (!processFetchInFlight_) {
                    refreshNow();
                }
            });

    // When Service A stops or crashes: reset appliedIntervalMs_ = -1 to re-sync the interval automatically when it comes back up
    connect(serviceWatcher_, &QDBusServiceWatcher::serviceUnregistered, this,
            [this](const QString& serviceName) {
                appliedIntervalMs_ = -1; // [NEW - Task 7 Hybrid]
                emit errorOccurred(QStringLiteral("D-Bus service stopped: %1").arg(serviceName));
            });
}

DBusMonitorClient::~DBusMonitorClient()
{
    unsubscribe();
}

void DBusMonitorClient::setInitialInterval(int intervalMs)
{
    desiredIntervalMs_ = qMax(100, intervalMs);
    processPollIntervalMs_ = qMax(2000, desiredIntervalMs_);
}

void DBusMonitorClient::subscribe()
{
    if (isSubscribed_ || !proxy_) {
        return;
    }

    if (!QDBusConnection::sessionBus().isConnected()) {
        emit errorOccurred(QStringLiteral("D-Bus Session Bus is not connected"));
        return;
    }

    // [CHANGE - Task 7 Hybrid]
    // 1. Approach 2 (Push): ONLY subscribe to 1 lightweight signal SystemInfoUpdated (no more ProcessListUpdated)
    connect(proxy_, &ComSystemmonitorMonitorInterface::SystemInfoUpdated,
            this, &DBusMonitorClient::onSystemInfoUpdated);

    isSubscribed_ = true;

    // [NEW - Task 7 Hybrid]
    // 2. Approach 1 (Async Pull): Start periodically pulling the process table gently (>= 2000ms)
    processPollTimer_->start(processPollIntervalMs_);

    qInfo() << "[DBusMonitorClient] Subscribed to SystemInfoUpdated on" << kObjectPath
            << "| Process pull every" << processPollIntervalMs_ << "ms";

    // 3. Send the interval from Settings down to Service A (also wakes up D-Bus Activation if the service isn't running)
    SetRefreshInterval(desiredIntervalMs_);

    // 4. Fetch the first snapshot immediately when the UI opens
    refreshNow();
}

void DBusMonitorClient::unsubscribe()
{
    // [NEW - Task 7 Hybrid] Stop the process table pull timer before disconnecting the signal listener
    if (processPollTimer_ && processPollTimer_->isActive()) {
        processPollTimer_->stop();
    }

    if (!isSubscribed_ || !proxy_) {
        return;
    }

    // [CHANGE - Task 7 Hybrid] Only disconnect the SystemInfoUpdated signal
    disconnect(proxy_, &ComSystemmonitorMonitorInterface::SystemInfoUpdated,
               this, &DBusMonitorClient::onSystemInfoUpdated);

    isSubscribed_ = false;
    qInfo() << "[DBusMonitorClient] Unsubscribed from SystemInfoUpdated";
}

bool DBusMonitorClient::isSubscribed() const
{
    return isSubscribed_;
}

// [CHANGE - Task 7 Hybrid] Split into 2 separate fetch functions so processPollTimer_ can call GetProcessList() alone
void DBusMonitorClient::refreshNow()
{
    fetchSystemInfo();
    fetchProcessList();
}

void DBusMonitorClient::fetchSystemInfo()
{
    if (!proxy_ || !QDBusConnection::sessionBus().isConnected()) {
        emit errorOccurred(QStringLiteral("D-Bus Service com.systemmonitor.Service is unavailable"));
        return;
    }

    // Call GetSystemInfo() asynchronously (doesn't block the UI)
    auto* sysWatcher = new QDBusPendingCallWatcher(proxy_->GetSystemInfo(), this);
    connect(sysWatcher, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher* call) {
                QDBusPendingReply<QVariantMap> reply = *call;
                if (isSubscribed_) {
                    if (reply.isValid()) {
                        emit systemInfoReceived(parseSystemInfo(reply.value()));
                    } else {
                        emit errorOccurred(reply.error().message());
                    }
                }
                call->deleteLater();
            });
}

void DBusMonitorClient::fetchProcessList()
{
    // [NEW - Task 7 Hybrid] If the previous pull of 300+ processes hasn't returned yet, skip to avoid queue buildup
    if (processFetchInFlight_) {
        return;
    }

    if (!proxy_ || !QDBusConnection::sessionBus().isConnected()) {
        emit errorOccurred(QStringLiteral("D-Bus Service com.systemmonitor.Service is unavailable"));
        return;
    }

    processFetchInFlight_ = true;

    // Call GetProcessList() asynchronously via QDBusPendingCallWatcher
    auto* procWatcher = new QDBusPendingCallWatcher(proxy_->GetProcessList(), this);
    connect(procWatcher, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher* call) {
                processFetchInFlight_ = false; // Unlock for the next cycle as soon as a response arrives
                QDBusPendingReply<QList<QVariantMap>> reply = *call;
                if (isSubscribed_) {
                    if (reply.isValid()) {
                        emit processListReceived(parseProcessList(reply.value()));
                    } else {
                        emit errorOccurred(reply.error().message());
                    }
                }
                call->deleteLater();
            });
}

// [CHANGE - Task 7 Hybrid] Receive overview data from the SystemInfoUpdated signal
void DBusMonitorClient::onSystemInfoUpdated(const QVariantMap& info)
{
    emit systemInfoReceived(parseSystemInfo(info));
}

// [REMOVED] Deleted onProcessListUpdated() because the process array is no longer received via Signal

SystemInfo DBusMonitorClient::parseSystemInfo(const QVariantMap& map) const
{
    SystemInfo info{};
    info.cpuUsage     = map.value(QStringLiteral("cpuUsage")).toDouble();
    info.memoryUsage  = map.value(QStringLiteral("memoryUsage")).toDouble();
    info.diskUsage    = map.value(QStringLiteral("diskUsage")).toDouble();
    info.processCount = map.value(QStringLiteral("processCount")).toInt();
    return info;
}

std::vector<ProcessInfo> DBusMonitorClient::parseProcessList(const QList<QVariantMap>& raw) const
{
    std::vector<ProcessInfo> processes;
    processes.reserve(static_cast<size_t>(raw.size()));

    for (const QVariantMap& item : raw) {
        ProcessInfo proc{};
        proc.pid   = item.value(QStringLiteral("pid")).toInt();
        proc.name  = item.value(QStringLiteral("name")).toString().toStdString();
        proc.state = item.value(QStringLiteral("state")).toString().toStdString();
        processes.push_back(std::move(proc));
    }
    return processes;
}

// Send the new interval down to Service A (for the SystemInfoUpdated signal) and adjust the process table pull cadence
void DBusMonitorClient::SetRefreshInterval(int intervalMs)
{
    // Clamp to a minimum of 100ms to match Service A's limit logic
    desiredIntervalMs_ = qMax(100, intervalMs);

    // [NEW - Task 7 Hybrid] GetProcessList() pull cadence minimum 2000ms (not slower than desiredIntervalMs_)
    const int newProcessPollMs = qMax(2000, desiredIntervalMs_);
    if (processPollIntervalMs_ != newProcessPollMs) {
        processPollIntervalMs_ = newProcessPollMs;
        if (processPollTimer_ && processPollTimer_->isActive()) {
            processPollTimer_->setInterval(processPollIntervalMs_);
        }
        qInfo() << "[DBusMonitorClient] Process pull interval updated to" << processPollIntervalMs_ << "ms";
    }

    // If not subscribed yet (e.g. autoConnect = false), only store the new value to apply when Refresh is pressed
    if (!isSubscribed_) {
        return;
    }

    qInfo() << "[DBusMonitorClient] Updating refresh interval to" << desiredIntervalMs_ << "ms...";

    if (!proxy_ || !QDBusConnection::sessionBus().isConnected()) {
        emit errorOccurred(QStringLiteral("Cannot update interval: D-Bus Session Bus is unavailable"));
        return;
    }

    const int appliedMs = desiredIntervalMs_;
    intervalCallInFlight_ = true; // [NEW] Mark that a call is pending a response

    QDBusPendingCall pendingCall = proxy_->SetRefreshInterval(appliedMs);
    auto* watcher = new QDBusPendingCallWatcher(pendingCall, this);

    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, appliedMs](QDBusPendingCallWatcher* call) {
                intervalCallInFlight_ = false;
                QDBusPendingReply<> reply = *call;
                if (reply.isValid()) {
                    appliedIntervalMs_ = appliedMs; // [NEW] Record that Service A has successfully applied the interval
                    qInfo() << "[DBusMonitorClient] Confirmed: refresh interval updated to" << appliedMs << "ms";

                    // If the user changed to another level while the old call was in flight -> sync the latest level too
                    if (isSubscribed_ && appliedIntervalMs_ != desiredIntervalMs_) {
                        SetRefreshInterval(desiredIntervalMs_);
                    }
                } else {
                    emit errorOccurred(reply.error().message());
                }
                call->deleteLater();
            });
}