#pragma once 

#include "monitor_data.h" // Thread-safe central data store from monitor_lib
#include <QObject>        // Required base class for QtDBus's Meta-Object mechanism
#include <QString>        // Qt string type (automatically maps to type 's' on D-Bus)

class MonitorDBusService : public QObject {
    // Enable MOC so QtDBus recognizes the class's slots/signals
    Q_OBJECT;

    // Declare the standard D-Bus Interface name for this object
    Q_CLASSINFO("D-Bus Interface", "com.systemmonitor.Monitor")

public: 
    // Service identifier (Bus Name) and object path (Object Path) on D-Bus
    static constexpr const char* kServiceName = "com.systemmonitor.Service";
    static constexpr const char* kObjectPath  = "/com/systemmonitor/Monitor";

    // Receive a MonitorData reference so it's ready to read system data in Task 2
    explicit MonitorDBusService(MonitorData& monitorData, QObject* parent = nullptr);
    ~MonitorDBusService() override;

    // Connect to the Session Bus and register the Object + Service Name
    bool registerOnBus(); 
    // Unregister from D-Bus when stopping the service
    void unregisterFromBus();

public slots:
    // Task 1: Keep only one Ping() function to verify seamless D-Bus communication via busctl
    QString Ping();
private:
    // Reference to the data shared with MonitorWorker
    MonitorData& monitorData_;

    // Status flag indicating whether it has been registered on D-Bus yet
    bool isRegistered_{false};
};