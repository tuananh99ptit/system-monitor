#include "dbus_service.h"           // D-Bus Service management class for Task 1
#include "monitor_data.h"           // Thread-safe central data store
#include "monitor_worker.h"         // Background thread reading metrics from /proc
#include "signal_handler.h"         // Project's SIGINT / SIGTERM signal handler

#include <QCoreApplication>         // Event Loop required for QtDBus to work
#include <QTimer>                   // Periodic timer to check the process shutdown signal
#include <iostream>
#include <unistd.h>

int main(int argc, char* argv[]) {
    // 1. Install the OS signal handlers (Ctrl+C / SIGTERM)
    if(!ShutdownSignal::Install()) {
        std::cerr << "[Service Error] Failed to install signal handlers\n";
        return 1; 
    }

    // 2. Initialize QCoreApplication as the Event Loop listening for messages from dbus-daemon
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName("monitor_service");
    QCoreApplication::setApplicationVersion("2.0.0");

    std::cout << "Monitor Service Started (pid=" << getpid() << ", ppid=" << getppid() << ")\n";

    // 3. Initialize the shared data area and run MonitorWorker reading /proc
    MonitorData monitorData;
    MonitorWorker worker(monitorData);
    worker.Start();

    // 4. Register the D-Bus Service (completely replaces the old UnixSocketServer)
    MonitorDBusService dbusService(monitorData);
    if(!dbusService.registerOnBus()) {
        std::cerr << "[Service Error] Failed to register D-Bus Service\n";
        worker.Stop();
        return 1;
    }

    // 5. Use a QTimer (200ms) to check the shutdown flag inside the Event Loop (no blocking while-sleep)
    QTimer shutdownTimer;
    QObject::connect(&shutdownTimer, &QTimer::timeout, &app, [&]() {
        if(ShutdownSignal::IsRequested()) {
            std::cout << "\n[Service] Stopping process...\n";
            shutdownTimer.stop();
            // Unregister from D-Bus first
            dbusService.unregisterFromBus();
            // Exit the app.exec() loop
            QCoreApplication::quit();
        }
    });
    shutdownTimer.start(200);

    // Run the service's main Event Loop
    const int exitCode = app.exec();

    // 6. Stop the data collection thread after D-Bus and the Event Loop have shut down
    worker.Stop();
    std::cout << "Monitor Service stopped.\n";
    return exitCode;
}