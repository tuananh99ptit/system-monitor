#pragma once

// Include the SystemInfo struct definition (cpuUsage, memoryUsage, diskUsage, processCount)
// and the MonitorData class managing data thread-safely with std::mutex.
#include "monitor_data.h"

// Include the ProcessInfo struct definition and the ProcessMonitor class dedicated to scanning processes from /proc.
#include "process_monitor.h"

// MANDATORY to #include <QList> right in the .h file (not just in the .cpp) because the auto-generated file
// monitor_adaptor.h will #include "dbus_service.h" and needs to know the QList<QVariantMap> type.
#include <QList>

// Base class of all Qt objects, must be inherited to use the Signal/Slot mechanism.
#include <QObject>

// Qt's standard Unicode string type used for the Service name, Object Path, and keys in QVariantMap.
#include <QString>

// Qt's timer used to trigger periodic D-Bus Signal emission (every 1000ms).
#include <QTimer>

// Key-value mapping type (QMap<QString, QVariant>), corresponding to the D-Bus signature "a{sv}".
// Also mandatory to #include right in the .h so monitor_adaptor.h can compile.
#include <QVariantMap>

// Declare the D-Bus service class publicly inheriting from QObject.
class MonitorDBusService : public QObject
{
    // Mandatory macro for Qt's MOC (Meta-Object Compiler) to generate code supporting
    // signals, slots, and introspection for this class.
    Q_OBJECT

    // Attach metadata identifying the standard D-Bus Interface name for this class.
    // The string "com.systemmonitor.Monitor" must match exactly the <interface> tag in the XML file.
    Q_CLASSINFO("D-Bus Interface", "com.systemmonitor.Monitor")

public:
    // Constant for the service name (Well-known Bus Name) registered on the D-Bus Session Bus.
    // Using constexpr const char* to store it directly in constant memory at compile time, with no dynamic allocation.
    static constexpr const char* kServiceName = "com.systemmonitor.Service";

    // Constant for the Object Path locating the Monitor object inside the service.
    static constexpr const char* kObjectPath  = "/com/systemmonitor/Monitor";

    // Constructor:
    // - monitorData: receives a reference to the data shared with the background MonitorWorker thread.
    // - parent: the parent QObject pointer managing the memory lifetime (default nullptr).
    // - explicit: prevents the compiler from implicitly converting MonitorData to MonitorDBusService.
    explicit MonitorDBusService(MonitorData& monitorData, QObject* parent = nullptr);

    // Destructor: marked override to ensure it correctly overrides QObject's virtual destructor,
    // internally calls unregisterFromBus() to cleanly remove the bus registration before the object is destroyed.
    ~MonitorDBusService() override;

    // Create the MonitorAdaptor, register the Object Path and Service Name on the Session Bus.
    // Returns true if registration succeeds, false if the service name is taken or the bus connection fails.
    bool registerOnBus();

    // Stop signal emission and remove the Object Path and Service Name from the Session Bus.
    void unregisterFromBus();

    // [New in Task 4] Start the QTimer to automatically emit D-Bus Signals at the intervalMs interval (default 1000ms).
    void startBroadcasting(int intervalMs = 1000);

    // [New in Task 4] Stop the D-Bus Signal emission timer.
    void stopBroadcasting();

public slots:
    // ==================== APPROACH 1: D-BUS METHODS (Client actively calls) ====================
    // Functions placed in the "public slots:" section are mapped by MonitorAdaptor into D-Bus Methods.

    // Return the 4 overall metrics as a QVariantMap (D-Bus signature: a{sv}).
    QVariantMap GetSystemInfo();

    // Return the list of running processes as a QList<QVariantMap> (D-Bus signature: aa{sv}).
    QList<QVariantMap> GetProcessList();

    // [New] Receive the new signal emission interval (ms) from Client B
    void SetRefreshInterval(int intervalMs);

signals:
    // ==================== APPROACH 2: D-BUS SIGNALS (Service actively emits) ====================
    // [New in Task 4] Functions declared in the "signals:" section only need a prototype (no body written in .cpp).
    // MOC generates the implementation automatically; when calling "emit SystemStatsUpdated(...)", MonitorAdaptor catches it and emits it to D-Bus.

    // Signal periodically emitting the 4 system metrics (name and parameters must match 100% the <signal name="SystemStatsUpdated"> tag in the XML).
    void SystemStatsUpdated(const QVariantMap& stats);

    // Signal periodically emitting the process list (matches 100% the <signal name="ProcessListUpdated"> tag in the XML).
    void ProcessListUpdated(const QList<QVariantMap>& processes);

private slots:
    // [New in Task 4] Internal function connected to the QTimer::timeout() signal,
    // running at each interval to read the latest data and emit the 2 D-Bus Signals above.
    void onBroadcastTimeout();

private:
    // Internal utility function: read MonitorData and pack it into a QVariantMap (shared by both GetSystemInfo and SystemStatsUpdated).
    QVariantMap buildSystemInfoMap() const;

    // Internal utility function: call ProcessMonitor and pack it into a QList<QVariantMap> (shared by both GetProcessList and ProcessListUpdated).
    QList<QVariantMap> buildProcessList() const;

    // Reference to the MonitorData object owned by main() (continuously updated by MonitorWorker on the background thread).
    MonitorData& monitorData_;

    // Object scanning the /proc directory to get the process list.
    // The "mutable" keyword allows calling processMonitor_.GetProcesses() inside the const function buildProcessList() const.
    mutable ProcessMonitor processMonitor_;

    // [New in Task 4] Pointer to the periodic signal emission timer, initialized to nullptr by default to avoid a garbage pointer.
    QTimer* broadcastTimer_{nullptr};

    // [New in Task 4] Stores the signal emission interval value in milliseconds (default 1000ms = 1 second).
    int broadcastIntervalMs_{1000};

    // Status flag recording whether the service has been successfully registered on the Session Bus,
    // helping avoid calling unregister twice (double unregister) and preventing signal emission before it's on the bus.
    bool isRegistered_{false};
};