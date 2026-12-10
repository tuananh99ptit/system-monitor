#include "dbus_service.h"

#include <QDBusConnection>          // Manages the connection to the Session Bus / System Bus
#include <QDBusError>               // Retrieves detailed error messages when a D-Bus operation fails
#include <QDebug>                   // Prints logs to the terminal using qInfo() / qCritical()

MonitorDBusService::MonitorDBusService(MonitorData& monitorData, QObject* parent) : QObject(parent), monitorData_(monitorData) {}

MonitorDBusService::~MonitorDBusService()
{
    // Automatically release the service name on D-Bus when the object is destroyed
    unregisterFromBus(); 
}

bool MonitorDBusService::registerOnBus() {
    // Connect to the current user's Session Bus
    QDBusConnection bus = QDBusConnection::sessionBus();
    if(!bus.isConnected()) {
        qCritical() << "[DBus] Cannot connect to Session Bus:" << bus.lastError().message();
        return false;
    }

    // Step 1: Register the Object Path first to export all public slots as D-Bus Methods
    const bool object_OK = bus.registerObject(kObjectPath, this, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals);
    if(!object_OK) {
        qCritical() << "[DBus] Failed to register object:" << kObjectPath << bus.lastError().message();
        return false;
    }

    // Step 2: Register the Service Name after the Object is ready to serve (avoiding a race condition)
    const bool service_OK = bus.registerService(kServiceName);
    if(!service_OK) {
        qCritical() << "[DBus] Failed to register service:" << kServiceName << bus.lastError().message();
        // Revoke the Object Path if service name registration fails
        bus.unregisterObject(kObjectPath);
        return false;
    }
    isRegistered_ = true;
    qInfo() << "[DBus] Service ready:" << kServiceName << "->" << kObjectPath;
    return true;
}

void MonitorDBusService::unregisterFromBus() {
    if(!isRegistered_) {
        // Skip if not registered yet or already unregistered
        return;
    }
    QDBusConnection bus = QDBusConnection::sessionBus();
    // Remove the object from the bus
    bus.unregisterObject(kObjectPath);
    // Release the Bus Name
    bus.unregisterService(kServiceName);
    isRegistered_ = false;
    qInfo() << "[DBus] Service unregistered:" << kServiceName;
}

QString MonitorDBusService::Ping()
{
    qInfo() << "[DBus] Ping() called by client";
    return QStringLiteral("Pong from Monitor D-Bus Service");
}