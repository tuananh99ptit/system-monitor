#ifndef CLIENT_DATA_H // Prevent duplicate inclusion of client_data.h
#define CLIENT_DATA_H

#include "monitor_data.h" // Inherit from MonitorData to store and read SystemInfo in a thread-safe manner
#include "protocol.h"     // Provides ipc::StatusPayload and ipc::ProcessEntry
#include <atomic>         // Provides std::atomic<bool> for the data status flags
#include <mutex>          // Provides std::mutex to protect the process list shared between threads
#include <vector>         // Provides std::vector to hold the ProcessEntry list

// Inherit publicly from MonitorData for compatibility with components already using MonitorData
class ClientData : public MonitorData {
public:
    // Update the overall status data received from the IPC Server into the MonitorData base class
    void update(const ipc::StatusPayload& payload) {
        SystemInfo info{};                                // Create a temporary overall data structure
        info.cpuUsage = payload.cpu;                      // Assign CPU %
        info.memoryUsage = payload.memory;                // Assign RAM %
        info.diskUsage = payload.disk;                    // Assign Disk %
        info.processCount = static_cast<int>(payload.processCount); // Assign total process count

        // Call MonitorData's Update() (which has an internal mutex) to store thread-safely
        Update(info);
        hasData_.store(true);                             // Mark that at least one overall status frame has been received
    }

    // Update the real process list received from the IPC Server (Task 7)
    void updateProcesses(const std::vector<ipc::ProcessEntry>& processes) {
        std::lock_guard<std::mutex> lock(processesMutex_); // Lock the mutex before writing the process list
        processes_ = processes;                             // Overwrite with the latest process list
        hasProcesses_.store(true);                          // Mark that process list data is available
    }

    // Get a copy of the latest process list in a thread-safe manner
    std::vector<ipc::ProcessEntry> getProcesses() const {
        std::lock_guard<std::mutex> lock(processesMutex_); // Lock the mutex when reading to avoid data races
        return processes_;                                  // Return a copy for the calling thread to use
    }

    // Check whether the client has received the first overall data frame from the server
    bool hasData() const {
        return hasData_.load();
    }

    // Check whether the client has received the process list from the server
    bool hasProcesses() const {
        return hasProcesses_.load();
    }

private:
    std::atomic<bool> hasData_{false};         // Flag indicating overall data (CPU/RAM/Disk/Count) is available
    std::atomic<bool> hasProcesses_{false};    // Flag indicating the real process list is available
    mutable std::mutex processesMutex_;        // Mutex protecting processes_ between the socket thread and the reading thread
    std::vector<ipc::ProcessEntry> processes_; // Stores the real process list (PID, name, state)
};

#endif // CLIENT_DATA_H