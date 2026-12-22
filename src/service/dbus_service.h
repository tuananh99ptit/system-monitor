#pragma once

// Defines the SystemInfo struct (cpuUsage, memoryUsage, diskUsage, processCount)
// and the MonitorData class that manages thread-safe data using std::mutex.
#include "monitor_data.h"

// Defines the ProcessInfo struct and the ProcessMonitor class that scans the /proc directory for the process list.
#include "process_monitor.h"

// REQUIRED to #include <QList> directly in the .h file (not only in the .cpp) because the auto-generated
// monitor_adaptor.h will #include "dbus_service.h" and needs to know the QList<QVariantMap> type for GetProcessList().
#include <QList>

// Base class of all Qt objects; inheritance is required to use the Signal/Slot mechanism.
#include <QObject>

// Qt's standard Unicode string type, used for the Service name, Object Path, and keys in QVariantMap.
#include <QString>

// Qt's timer used to trigger periodic D-Bus Signal emission (default 1000ms).
#include <QTimer>

// Key-value map type (QMap<QString, QVariant>), corresponding to the D-Bus signature "a{sv}".
// Required to #include directly in the .h so monitor_adaptor.h can compile.
#include <QVariantMap>

// Declaration of the D-Bus service class, publicly inheriting from QObject.
class MonitorDBusService : public QObject
{
    // Mandatory macro so Qt's MOC (Meta-Object Compiler) generates support code
    // for signals, slots, and introspection for this class.
    Q_OBJECT

    // Attach metadata specifying the standard D-Bus Interface name for the class.
    // The string "com.systemmonitor.Monitor" must exactly match the <interface> tag in the XML file.
    Q_CLASSINFO("D-Bus Interface", "com.systemmonitor.Monitor")

public:
    // Constant for the service name (Well-known Bus Name) registered on the D-Bus Session Bus.
    // Use constexpr const char* to place it in constant memory at compile time, with no dynamic allocation.
    static constexpr const char* kServiceName = "com.systemmonitor.Service";

    // Constant for the Object Path locating the Monitor object inside the service.
    static constexpr const char* kObjectPath  = "/com/systemmonitor/Monitor";

    // Constructor:
    // - monitorData: receives a reference to the shared data region with the background MonitorWorker thread.
    // - parent: pointer to the parent QObject that manages the memory lifetime (default nullptr).
    // - explicit: prevents the compiler from implicitly converting MonitorData to MonitorDBusService.
    explicit MonitorDBusService(MonitorData& monitorData, QObject* parent = nullptr);

    // Destructor: marked override to ensure it correctly overrides QObject's virtual destructor;
    // internally calls unregisterFromBus() to clean up the bus registration before destroying the object.
    ~MonitorDBusService() override;

    // Create the MonitorAdaptor and register the Object Path and Service Name on the Session Bus.
    // Returns true if registration succeeds, false if there is a name conflict or bus connection error.
    bool registerOnBus();

    // Stop broadcasting the signal, remove the Object Path, and return the Service Name on the Session Bus.
    void unregisterFromBus();

    // Start the QTimer to automatically broadcast the lightweight SystemInfoUpdated signal at intervalMs (default 1000ms).
    void startBroadcasting(int intervalMs = 1000);

    // Stop the periodic signal broadcast QTimer.
    void stopBroadcasting();

public slots:
    // ==================== APPROACH 1: D-BUS METHODS (Client actively calls) ====================
    // Functions under "public slots:" are mapped by MonitorAdaptor to D-Bus Methods.

    // Returns the overview metrics as a QVariantMap (D-Bus signature: a{sv}).
    // Called by the Client when the app first opens (triggering D-Bus Activation) or when Refresh is pressed.
    QVariantMap GetSystemInfo();

    // [IMPORTANT ROLE IN HYBRID] Returns the list of 300+ processes as QList<QVariantMap> (D-Bus signature: aa{sv}).
    // In Task 7, this heavy data is ONLY sent when the Client actively calls asyncCall("GetProcessList").
    QList<QVariantMap> GetProcessList();

    // Handle the request to change the signal broadcast interval (ms) sent down from Client B.
    void SetRefreshInterval(int intervalMs);

signals:
    // ==================== APPROACH 2: D-BUS SIGNAL (Service actively broadcasts) ====================
    // Functions declared under "signals:" only need a prototype (no function body in the .cpp).
    // MOC auto-generates the implementation; when "emit SystemInfoUpdated(...)" is called, MonitorAdaptor catches it and pushes it to D-Bus.

    // [CHANGE - Task 7 Hybrid]
    // Renamed from SystemStatsUpdated(const QVariantMap& stats) -> SystemInfoUpdated(const QVariantMap& info)
    // to match 100% the <signal name="SystemInfoUpdated"><arg name="info" type="a{sv}"/></signal> tag in the XML.
    void SystemInfoUpdated(const QVariantMap& info);

    // [REMOVED - Task 7 Hybrid]
    // Delete: void ProcessListUpdated(const QList<QVariantMap>& processes);
    // Reason: The large process array is no longer broadcast periodically via Signal to avoid wasting D-Bus daemon bandwidth.

private slots:
    // [COMMENT CHANGE - Task 7 Hybrid]
    // Internal function connected to QTimer::timeout(): each period only reads the lightweight snapshot and emits the single SystemInfoUpdated signal.
    void onBroadcastTimeout();

private:
    // Internal utility function: reads MonitorData and packages it into a QVariantMap (shared by GetSystemInfo and SystemInfoUpdated).
    QVariantMap buildSystemInfoMap() const;

    // Internal utility function: calls ProcessMonitor and packages it into a QList<QVariantMap> (now only used for the GetProcessList RPC).
    QList<QVariantMap> buildProcessList() const;

    // Reference to the MonitorData object owned by main() (continuously updated by MonitorWorker on the background thread).
    MonitorData& monitorData_;

    // Object that scans the /proc directory to get the process list.
    // The "mutable" keyword allows calling processMonitor_.GetProcesses() inside the const buildProcessList() const function.
    mutable ProcessMonitor processMonitor_;

    // Pointer to the periodic signal broadcast timer, initialized to nullptr to avoid a garbage pointer.
    QTimer* broadcastTimer_{nullptr};

    // Stores the signal broadcast interval in milliseconds (default 1000ms = 1 second).
    int broadcastIntervalMs_{1000};

    // Flag indicating whether the service has been successfully registered on the Session Bus,
    // helping to avoid double unregister and to block signal emission before it is on the bus.
    bool isRegistered_{false};
};