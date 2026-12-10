#include "dbus_polling_client.h"
#include "monitor_proxy.h"          // Include the auto-generated header from CMake to call functions on ComSystemmonitorMonitorInterface

#include <QDBusConnection>          // Provides a connection to the current user's Session Bus
#include <QDBusMetaType>            // Provides qDBusRegisterMetaType to register the composite aa{sv} data type
#include <QDBusPendingCall>         // Represents a D-Bus request already sent and awaiting a result
#include <QDBusPendingCallWatcher>  // A watcher attached to the Event Loop that emits finished() as soon as a response arrives
#include <QDBusPendingReply>        // Unpacks the data returned from a D-Bus message into the correct C++ type

DBusPollingClient::DBusPollingClient(QObject* parent)
    : QObject(parent)
    , pollTimer_(new QTimer(this))  // Create the QTimer with parent = this so Qt frees it automatically when the client is destroyed
{
    // 1. Register the QList<QVariantMap> type (D-Bus signature: aa{sv}) with QtDBus's serialization system.
    //    Without this line, QDBusPendingReply<QList<QVariantMap>> will fail to decode the process array.
    qDBusRegisterMetaType<QList<QVariantMap>>();

    // 2. Create the Proxy object pointing to Service A on the Session Bus.
    //    Every function call on proxy_ is automatically packed into a D-Bus message sent to dbus-daemon.
    proxy_ = new ComSystemmonitorMonitorInterface(
        QString::fromLatin1(kServiceName), // "com.systemmonitor.Service"
        QString::fromLatin1(kObjectPath),  // "/com/systemmonitor/Monitor"
        QDBusConnection::sessionBus(),     // Connect via the Session Bus (same bus as monitor_service)
        this                               // Set parent = this for automatic lifetime management
    );

    // 3. Connect the QTimer's timeout event to the pollNow() slot to automatically refresh data
    connect(pollTimer_, &QTimer::timeout, this, &DBusPollingClient::pollNow);
}

DBusPollingClient::~DBusPollingClient() {
    // Stop the timer before releasing resources
    stopPolling();
}

void DBusPollingClient::startPolling() {
    // Start repeated ticking every intervalMs_ milliseconds
    pollTimer_->start(intervalMs_);
    // Trigger the first cycle immediately so the UI has data right away (without waiting 1 second)
    pollNow();
}

void DBusPollingClient::stopPolling()
{
    if (pollTimer_->isActive()) {
        // Stop emitting timeout signals
        pollTimer_->stop();
    }
}

void DBusPollingClient::setPollingInterval(int intervalMs)
{
    intervalMs_ = intervalMs; // Store the new interval value
    if (pollTimer_->isActive()) {
        pollTimer_->setInterval(intervalMs_); // Immediately update the tick rate if the timer is running
    }
}

bool DBusPollingClient::isPolling() const
{
    return pollTimer_->isActive(); // Return true if the timer is active
}

void DBusPollingClient::pollNow()
{
    // Check whether Service A is validly registered on the Session Bus
    if (!proxy_ || !proxy_->isValid()) {
        emit errorOccurred(QStringLiteral("D-Bus Service com.systemmonitor.Service is unavailable"));
        return;
    }

    // Send two asynchronous (non-blocking) requests in parallel without blocking the GUI thread
    requestSystemInfo();
    requestProcessList();
}


void DBusPollingClient::requestSystemInfo()
{
    // Call GetSystemInfo() on the Proxy: this sends a D-Bus message and immediately returns a QDBusPendingCall ticket
    QDBusPendingCall pendingCall = proxy_->GetSystemInfo();

    // Create a Watcher wrapping the ticket to monitor the response status on the QApplication Event Loop
    auto* watcher = new QDBusPendingCallWatcher(pendingCall, this);

    // When Service A finishes responding, the Watcher automatically emits finished() and runs the lambda below
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher* call) {
                // Unpack the response message into the expected return type QVariantMap (a{sv}) defined in the XML
                QDBusPendingReply<QVariantMap> reply = *call;

                if (reply.isValid()) {
                    const QVariantMap map = reply.value(); // Get the key-value data map

                    // Extract each field from the QVariantMap and assign it to the GUI's SystemInfo struct
                    SystemInfo info;
                    info.cpuUsage     = map.value(QStringLiteral("cpuUsage")).toDouble();
                    info.memoryUsage  = map.value(QStringLiteral("memoryUsage")).toDouble();
                    info.diskUsage    = map.value(QStringLiteral("diskUsage")).toDouble();
                    info.processCount = map.value(QStringLiteral("processCount")).toInt();

                    // Emit the signal to notify DashboardWidget to update the UI
                    emit systemInfoReceived(info);
                } else {
                    // If the request times out or Service A just shut down, report the error outward
                    emit errorOccurred(reply.error().message());
                }

                // REQUIRED: Free the Watcher's memory after processing the response to avoid a memory leak
                call->deleteLater();
            });
}

void DBusPollingClient::requestProcessList()
{
    // Call GetProcessList() asynchronously through the Proxy
    QDBusPendingCall pendingCall = proxy_->GetProcessList();

    // Create a Watcher to monitor GetProcessList()'s response
    auto* watcher = new QDBusPendingCallWatcher(pendingCall, this);

    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher* call) {
                // Unpack the response message into the QList<QVariantMap> type (aa{sv})
                QDBusPendingReply<QList<QVariantMap>> reply = *call;

                if (reply.isValid()) {
                    const QList<QVariantMap> rawList = reply.value();

                    // Convert the QVariantMap list into std::vector<ProcessInfo> as required by ProcessTableWidget
                    std::vector<ProcessInfo> processes;
                    processes.reserve(static_cast<size_t>(rawList.size())); // Pre-allocate vector capacity to optimize speed

                    for (const QVariantMap& item : rawList) {
                        ProcessInfo proc;
                        proc.pid   = item.value(QStringLiteral("pid")).toInt();
                        proc.name  = item.value(QStringLiteral("name")).toString().toStdString();
                        proc.state = item.value(QStringLiteral("state")).toString().toStdString();
                        processes.push_back(std::move(proc)); // Move the struct into the vector to avoid redundant string copies
                    }

                    // Emit the signal pushing the process list to the GUI table
                    emit processListReceived(processes);
                } else {
                    emit errorOccurred(reply.error().message());
                }

                // Free the Watcher after completion
                call->deleteLater();
            });
}