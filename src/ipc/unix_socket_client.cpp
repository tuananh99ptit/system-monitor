#include "unix_socket_client.h" // Declares the UnixSocketClient class
#include "protocol.h"           // Provides ipc::Protocol to frame requests and parse responses

#include <chrono>       // Provides std::chrono::milliseconds for the wait interval and backoff
#include <cstring>      // Provides std::memset and std::strncpy for sockaddr_un
#include <iostream>     // Provides std::cout, std::cerr and perror()
#include <sys/socket.h> // Provides socket(), connect(), shutdown()
#include <sys/un.h>     // Defines struct sockaddr_un for Unix Domain Socket
#include <unistd.h>     // Provides close()
#include <vector>       // Provides std::vector holding ipc::ProcessEntry

// Constructor: stores the socket path and a reference to the shared ClientData
UnixSocketClient::UnixSocketClient(ClientData& clientData, const std::string& socketPath)
    : socketPath_(socketPath), clientData_(clientData) {}

// Destructor: automatically calls stop() to stop the background thread and close the socket per RAII
UnixSocketClient::~UnixSocketClient() {
    stop();
}

// Start the client's background communication thread
bool UnixSocketClient::start() {
    // If the thread is already running, don't create another one
    if (running_.load()) {
        return true;
    }

    // Set running_ = true before creating the std::thread to avoid a race condition when entering run()
    running_.store(true);

    // Launch the UnixSocketClient::run member function on the background thread
    socketThread_ = std::thread(&UnixSocketClient::run, this);
    return true;
}

// Stop the background thread safely (Graceful Shutdown)
void UnixSocketClient::stop() {
    // Lower running_ to false; if it was already false, join (if needed) and return
    if (!running_.exchange(false)) {
        if (socketThread_.joinable()) {
            socketThread_.join();
        }
        return;
    }

    // Lock fdMutex_ and call shutdown() to wake it up immediately if it's blocked in recv()/connect()
    {
        std::lock_guard<std::mutex> lock(fdMutex_);
        if (socketFd_ >= 0) {
            shutdown(socketFd_, SHUT_RDWR);
        }
    }

    // Wait for the background thread to fully finish before closing the socket descriptor
    if (socketThread_.joinable()) {
        socketThread_.join();
    }

    // Close the socket descriptor after the background thread has fully stopped
    closeSocket();
    std::cout << "[Client] Socket thread stopped safely.\n";
}

// Check whether the client thread is running
bool UnixSocketClient::isRunning() const {
    return running_.load();
}

// Connect to the Monitor Service via Unix Domain Socket
bool UnixSocketClient::connectToServer() {
    // Create a stream socket in the AF_UNIX address family
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("[Client Error] Failed to create socket");
        return false;
    }

    // Initialize the Unix Domain Socket address structure
    struct sockaddr_un addr{};
    std::memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, socketPath_.c_str(), sizeof(addr.sun_path) - 1);

    // Connect to the Monitor Service's socket file; on failure, close the fd and return false
    if (connect(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("[Client Error] Failed to connect to Server (Monitor Service not running?)");
        close(fd);
        return false;
    }

    // Store the valid socket descriptor in socketFd_ under the protection of fdMutex_
    {
        std::lock_guard<std::mutex> lock(fdMutex_);
        socketFd_ = fd;
    }

    std::cout << "[Client] Connected to Server at: " << socketPath_ << "\n";
    return true;
}

// Close the socket descriptor safely under the mutex
void UnixSocketClient::closeSocket() {
    std::lock_guard<std::mutex> lock(fdMutex_);
    if (socketFd_ >= 0) {
        close(socketFd_);
        socketFd_ = -1;
    }
}

// Main loop of the background thread: shares a single socket connection to request both get_status and get_processes
void UnixSocketClient::run() {
    while (running_.load()) {
        // If not yet connected to the service, wait 1 second (10 x 100ms) and retry
        if (!connectToServer()) {
            for (int i = 0; i < 10 && running_.load(); ++i) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            continue;
        }

        // Data exchange loop once successfully connected to the server
        while (running_.load()) {
            // 1. Build and send the request {"type":"get_status"} on the current socket connection
            std::string statusRequest = ipc::Protocol::CreateGetStatusRequest();
            if (!ipc::Protocol::SendMessage(socketFd_, statusRequest)) {
                std::cerr << "[Client Error] Connection lost while sending get_status Request.\n";
                break; // Connection lost -> exit the inner loop to try reconnecting
            }

            // 2. Receive the JSON response for get_status from the server
            std::string statusResponse;
            if (!ipc::Protocol::ReceiveMessage(socketFd_, statusResponse)) {
                std::cerr << "[Client] Server closed the connection during get_status.\n";
                break; // Server closed the connection -> exit the inner loop
            }

            // 3. Parse the JSON response into StatusPayload and store it in ClientData
            ipc::StatusPayload parsedStatus{};
            if (ipc::Protocol::ParseStatusRespone(statusResponse, parsedStatus)) {
                clientData_.update(parsedStatus);
            } else {
                std::cerr << "[Client Warning] Failed to parse get_status JSON Response.\n";
            }

            // 4. Then send the request {"type":"get_processes"} on the SAME socketFd_ (no new connection opened)
            std::string procRequest = ipc::Protocol::CreateGetProcessesRequest();
            if (!ipc::Protocol::SendMessage(socketFd_, procRequest)) {
                std::cerr << "[Client Error] Connection lost while sending get_processes Request.\n";
                break; // Send error -> exit the inner loop to reconnect
            }

            // 5. Receive the JSON array response of processes from the server
            std::string procResponse;
            if (!ipc::Protocol::ReceiveMessage(socketFd_, procResponse)) {
                std::cerr << "[Client] Server closed the connection during get_processes.\n";
                break; // Connection lost -> exit the inner loop
            }

            // 6. Parse the JSON process array into vector<ProcessEntry> and update ClientData
            std::vector<ipc::ProcessEntry> parsedProcesses;
            if (ipc::Protocol::ParseProcessesResponse(procResponse, parsedProcesses)) {
                clientData_.updateProcesses(parsedProcesses);
            } else {
                std::cerr << "[Client Warning] Failed to parse get_processes JSON Response.\n";
            }

            // 7. Sleep 1 second (split into 10 x 100ms) before the next cycle so stop() responds quickly
            for (int i = 0; i < 10 && running_.load(); ++i) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }

        // Close the current socket before returning to the outer loop to retry connecting
        closeSocket();
    }
}