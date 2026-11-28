#include "unix_socket_server.h"
#include "protocol.h"

#include <cctype>       // Provides std::isdigit() and std::isspace() when reading /proc
#include <cstdlib>      // Provides std::strtol() to convert a PID directory name to an integer
#include <cstring>      // Provides std::memset and std::strncpy
#include <dirent.h>     // Provides opendir(), readdir(), closedir() to traverse the /proc directory
#include <fstream>      // Provides std::ifstream to read /proc/<pid>/stat
#include <iostream>     // Provides std::cout, std::cerr and perror()
#include <string>       // Provides std::string
#include <sys/socket.h> // Provides socket(), bind(), listen(), accept(), shutdown()
#include <sys/un.h>     // Provides struct sockaddr_un for Unix Domain Socket
#include <unistd.h>     // Provides close(), unlink()
#include <vector>       // Provides std::vector holding the ProcessEntry list

namespace {

// Check whether the string is all digits (only numeric directories in /proc are processes)
bool IsNumericPid(const char* name) {
    if (!name || *name == '\0') { // An empty or null string is not a valid PID
        return false;
    }
    for (const char* p = name; *p != '\0'; ++p) { // Iterate over each character of the directory name
        if (!std::isdigit(static_cast<unsigned char>(*p))) { // Non-digit character -> skip (e.g., "net", "self")
            return false;
        }
    }
    return true;
}

// Normalize the state character in /proc/<pid>/stat to a human-readable label for the GUI table
std::string NormalizeProcessState(char rawState) {
    switch (rawState) {
        case 'R':
            return "RUN";
        case 'S':
            return "SLEEP";
        case 'D':
            return "DISK_SLEEP";
        case 'I':
            return "IDLE";
        case 'Z':
            return "ZOMBIE";
        case 'T':
            return "STOP";
        case 't':
            return "TRACE_STOP";
        case 'X':
        case 'x':
            return "DEAD";
        default:
            return std::string(1, rawState);
    }
}

// Scan /proc/<pid>/stat to collect the real process list (PID, NAME, STATE)
std::vector<ipc::ProcessEntry> CollectProcessesFromProc() {
    std::vector<ipc::ProcessEntry> processes; // Resulting process list

    DIR* procDir = opendir("/proc"); // Open the Linux kernel's virtual /proc directory
    if (!procDir) {
        return processes; // If /proc cannot be opened, return an empty list
    }

    struct dirent* entry = nullptr;
    while ((entry = readdir(procDir)) != nullptr) { // Iterate over each entry inside /proc
        if (!IsNumericPid(entry->d_name)) {          // Keep only directories whose name is a numeric PID
            continue;
        }

        char* endPtr = nullptr;
        long parsedPid = std::strtol(entry->d_name, &endPtr, 10); // Convert the directory name to an integer PID
        if (endPtr == entry->d_name || parsedPid <= 0) {
            continue;
        }

        std::string statPath = std::string("/proc/") + entry->d_name + "/stat"; // Path to /proc/<pid>/stat
        std::ifstream statFile(statPath);
        if (!statFile.is_open()) { // The process may have just exited or we lack read permission -> skip safely
            continue;
        }

        std::string statLine;
        if (!std::getline(statFile, statLine)) { // Read the main information line of the process
            continue;
        }

        // The standard format of /proc/<pid>/stat is: <pid> (<comm>) <state> ...
        // Use find('(') and rfind(')') because the process name <comm> may contain parentheses or spaces
        size_t openParen = statLine.find('(');
        size_t closeParen = statLine.rfind(')');
        if (openParen == std::string::npos || closeParen == std::string::npos || closeParen <= openParen) {
            continue;
        }

        std::string procName = statLine.substr(openParen + 1, closeParen - openParen - 1); // Extract the process name inside (...)

        size_t stateIdx = closeParen + 1;
        while (stateIdx < statLine.size() && std::isspace(static_cast<unsigned char>(statLine[stateIdx]))) {
            ++stateIdx; // Skip whitespace after the ')' to reach the state character
        }
        if (stateIdx >= statLine.size()) {
            continue;
        }

        ipc::ProcessEntry item;
        item.pid = static_cast<int>(parsedPid);         // Assign the PID
        item.name = std::move(procName);                // Assign the process name
        item.state = NormalizeProcessState(statLine[stateIdx]); // Assign the normalized state
        processes.push_back(std::move(item));           // Add to the returned list
    }

    closedir(procDir); // Close the /proc directory to avoid leaking descriptors
    return processes;
}

} // namespace

// Constructor: Initialize socket path and store reference to the MonitorData store
UnixSocketServer::UnixSocketServer(MonitorData& monitorData, const std::string& socketPath)
    : socketPath_(socketPath)
    , monitorData_(monitorData) {
}

// Destructor: Automatically call stop() to safely clean up resources following RAII when the object is destroyed
UnixSocketServer::~UnixSocketServer() {
    stop();
}

// Initialize the server-side listening socket
bool UnixSocketServer::initServerSocket() {
    // Create a stream socket file descriptor using the Unix address family (AF_UNIX)
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("[Server Error] socket() failed");
        return false;
    }

    // Remove the old socket file on disk if the previous process terminated abruptly
    unlink(socketPath_.c_str());

    // Initialize the Unix Domain Socket address structure
    struct sockaddr_un addr{};
    std::memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, socketPath_.c_str(), sizeof(addr.sun_path) - 1);

    // Bind the socket to the file path /tmp/system_monitor.sock
    if (bind(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("[Server Error] bind() failed");
        close(fd);
        return false;
    }

    // Put the socket into listening state for Client connections (max 5 pending connections / Backlog = 5)
    if (listen(fd, 5) < 0) {
        perror("[Server Error] listen() failed");
        close(fd);
        unlink(socketPath_.c_str());
        return false;
    }

    // Store serverFd_ under mutex protection
    {
        std::lock_guard<std::mutex> lock(fdMutex_);
        serverFd_ = fd;
    }
    std::cout << "[Server] Unix Socket Server is listening at: " << socketPath_ << "\n";
    return true;
}

// Start the server: call initServerSocket and spawn the background socketThread_
bool UnixSocketServer::start() {
    // Avoid duplicate initialization if the Server is already running
    if (running_.load()) {
        return true;
    }
    // If socket initialization fails, return false
    if (!initServerSocket()) {
        return false;
    }
    running_.store(true);
    // Create a background thread executing the run() method of the current object
    socketThread_ = std::thread(&UnixSocketServer::run, this);
    return true;
}

// Safely stop the Server (Graceful Shutdown)
void UnixSocketServer::stop() {
    // Lower the running_ flag to false; if already stopped, just check joinable and return
    if (!running_.exchange(false)) {
        if (socketThread_.joinable()) {
            socketThread_.join();
        }
        return;
    }

    // Call shutdown() on both clientFd_ and serverFd_ to immediately wake up
    // blocking calls such as accept() or send() running inside socketThread_
    {
        std::lock_guard<std::mutex> lock(fdMutex_);
        if (clientFd_ >= 0) {
            shutdown(clientFd_, SHUT_RDWR);
        }
        if (serverFd_ >= 0) {
            shutdown(serverFd_, SHUT_RDWR);
        }
    }

    // Wait for the background socketThread_ to finish completely
    if (socketThread_.joinable()) {
        socketThread_.join();
    }

    // Close the File Descriptors and delete the virtual socket file on disk
    closeSockets();
    unlink(socketPath_.c_str());
    std::cout << "[Server] Unix Socket Server stopped safely.\n";
}

// Check the running status of the server
bool UnixSocketServer::isRunning() const {
    return running_.load();
}

// Dedicated function to handle the Request / Response model with a specific client connection
void UnixSocketServer::handleClient(int clientFd) {
    while (running_.load()) {
        std::string requestJson;

        // Receive Request message from Client (Blocking data read over socket)
        if (!ipc::Protocol::ReceiveMessage(clientFd, requestJson)) {
            break; // Exit loop if client disconnects or a transmission error occurs
        }

        // Parse the command type from the received JSON Request string
        std::string reqType = ipc::Protocol::ParseRequestType(requestJson);
        if (reqType == "get_status") {
            // Retrieve the latest hardware metrics from MonitorData store (updated by Worker Thread)
            auto data = monitorData_.Get();

            // Convert data to the StatusPayload structure of the Protocol layer
            ipc::StatusPayload payload{};
            payload.cpu = data.cpuUsage;
            payload.memory = data.memoryUsage;
            payload.disk = data.diskUsage;
            payload.processCount = data.processCount;

            // Create JSON Response string and send it back to the Client via socket
            std::string responseJson = ipc::Protocol::CreateStatusResponse(payload);
            if (!ipc::Protocol::SendMessage(clientFd, responseJson)) {
                break; // Exit loop if sending fails
            }
        } else if (reqType == "get_processes") {
            // Read the real process list from /proc
            std::vector<ipc::ProcessEntry> processes = CollectProcessesFromProc();

            // Pack the process list into a JSON array and send it over the socket (with a 4-byte length header)
            std::string responseJson = ipc::Protocol::CreateProcessesResponse(processes);
            if (!ipc::Protocol::SendMessage(clientFd, responseJson)) {
                break; // Exit loop if sending the response fails or the client disconnects
            }
        }
    }
}

// Safely close clientFd_ and serverFd_ under mutex protection
void UnixSocketServer::closeSockets() {
    std::lock_guard<std::mutex> lock(fdMutex_);
    if (clientFd_ >= 0) {
        close(clientFd_);
        clientFd_ = -1;
    }
    if (serverFd_ >= 0) {
        close(serverFd_);
        serverFd_ = -1;
    }
}

// Main loop running on the background thread to wait for Client connections
void UnixSocketServer::run() {
    while (running_.load()) {
        std::cout << "[Server] Waiting for Client connection...\n";
        // accept() is a Blocking Call: waits indefinitely until a Client connects
        int acceptedFd = accept(serverFd_, nullptr, nullptr);
        if (acceptedFd < 0) {
            if (!running_.load()) {
                break; // Exit loop if the server is shutting down and accept was interrupted
            }
            continue;
        }

        // Store the current clientFd_ under mutex protection
        {
            std::lock_guard<std::mutex> lock(fdMutex_);
            clientFd_ = acceptedFd;
        }
        std::cout << "[Server] Client connected (clientFd = " << acceptedFd << ")\n";

        // Continuously serve the Request/Response model for this client until they disconnect
        handleClient(acceptedFd);

        // Clean up clientFd_ after the client disconnects
        {
            std::lock_guard<std::mutex> lock(fdMutex_);
            if (clientFd_ >= 0) {
                close(clientFd_);
                clientFd_ = -1;
            }
        }
        std::cout << "[Server] Client disconnected. Ready for a new client.\n";
    }
}