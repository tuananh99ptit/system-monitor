#include "monitor_data.h"
#include "monitor_worker.h"
#include "signal_handler.h"
#include "unix_socket_server.h"
#include <chrono>
#include <iostream>
#include <unistd.h>

int main() {
    // 1. Install system signal handlers (SIGINT, SIGTERM) to stop the service gracefully
    if (!ShutdownSignal::Install()) {
        std::cerr << "[Service Error] Failed to install signal handlers\n";
        return 1;
    }

    // Print the PID and PPID of the service process for easy tracking/management
    std::cout << "Monitor Service Started (pid=" << getpid() << ", ppid=" << getppid() << ")\n";

    // 2. Initialize the thread-safe central data area
    MonitorData monitorData;

    // 3. Start the worker thread that periodically collects system metrics
    MonitorWorker worker(monitorData);
    worker.Start();

    // 4. Start UnixSocketServer listening at /tmp/system_monitor.sock
    // The handling of "get_status" and "get_processes" requests is inside UnixSocketServer
    UnixSocketServer server(monitorData, "/tmp/system_monitor.sock");
    if (!server.start()) {
        std::cerr << "[Service Error] Failed to start UnixSocketServer\n";
        worker.Stop(); // Stop the worker if the socket server fails to start
        return 1;
    }

    // 5. The main thread sleeps waiting for a stop signal, checking every 1 second to save CPU
    while (!ShutdownSignal::IsRequested()) {
        ShutdownSignal::SleepUnlessRequested(std::chrono::seconds(1));
    }

    // 6. Shut down in reverse order: stop the socket server first, then stop the worker
    std::cout << "\n[Service] Stopping process...\n";
    server.stop();
    worker.Stop();

    std::cout << "Monitor Service stopped.\n";
    return 0;
}