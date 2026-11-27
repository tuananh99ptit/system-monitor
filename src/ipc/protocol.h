#ifndef IPC_PROTOCOL_H          // Header guard preventing duplicate inclusion of protocol.h
#define IPC_PROTOCOL_H

#include <cstdint>              // Provides fixed-size integer types such as uint32_t
#include <string>               // Provides std::string for the JSON payload and process name/state
#include <vector>               // Provides std::vector for the ProcessEntry list

namespace ipc {

// Maximum size limit of a single message (1 MB) to avoid huge allocations if the header is corrupt
constexpr uint32_t MAX_MESSAGE_SIZE = 1024 * 1024;

// Response data structure containing the overall system metrics returned from the Server
struct StatusPayload {
    double cpu = 0.0 ;          // CPU usage percentage (%)
    double memory = 0.0;        // RAM usage percentage (%)
    double disk = 0.0 ;         // Disk usage percentage (%)
    double processCount = 0.0;  // Total number of processes running on the system
};

// Data structure representing a single process in Task 7
struct ProcessEntry {
    int pid = 0;                // Process identifier (PID)
    std::string name;           // Process name
    std::string state;          // Process state (e.g., RUN, SLEEP, ZOMBIE)
};

// Static utility class handling message framing and JSON serialize/deserialize over the socket
class Protocol {
public:
    // =================================================================================
    // 1. MESSAGE FRAMING LAYER (PREVENTS PACKET COALESCING / PARTIAL READS ON STREAM SOCKETS)
    // =================================================================================

    // Send a complete JSON message: [4-byte length (htonl)] + [N-byte JSON string]
    static bool SendMessage(int sockFd, const std::string& jsonPayload);

    // Receive a complete JSON message from the socket and store it in outJsonPayload
    static bool ReceiveMessage(int sockFd, std::string& outJsonPayload);

    // ================================================================================
    // 2. SERIALIZATION & DESERIALIZATION LAYER (JSON REQUEST / RESPONSE)
    // ================================================================================

    // Client -> Server: create the JSON request string {"type":"get_status"}
    static std::string CreateGetStatusRequest();

    // Client -> Server: create the JSON request string {"type":"get_processes"} for Task 7
    static std::string CreateGetProcessesRequest();

    // Generic request creation function based on the "type" field
    static std::string CreateRequest(const std::string& type);

    // Server: read the value of the "type" field from the JSON request (e.g., "get_status" or "get_processes")
    static std::string ParseRequestType(const std::string& jsonRequest);

    // Server -> Client: convert StatusPayload into a JSON response string
    static std::string CreateStatusResponse(const StatusPayload& status);
    
    // Client: convert the JSON response string into a StatusPayload struct
    static bool ParseStatusRespone(const std::string& jsonResponse, StatusPayload& outStatus);

    // Server -> Client: convert the process list into a JSON array string
    static std::string CreateProcessesResponse(const std::vector<ProcessEntry>& processes);

    // Client: convert the JSON array string into std::vector<ProcessEntry>
    static bool ParseProcessesResponse(const std::string& jsonResponse, std::vector<ProcessEntry>& outProcesses);

private:
    // Ensure exactly `length` bytes are sent to the kernel (handles partial writes and EINTR)
    static bool SendAll(int sockFd, const void* buffer, size_t length);

    // Ensure exactly `length` bytes are read from the kernel (handles partial reads and EINTR)
    static bool RecvAll(int sockFd, void* buffer, size_t length);
};

} // namespace ipc

#endif // IPC_PROTOCOL_H