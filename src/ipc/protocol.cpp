#include "protocol.h"       // Declares the Protocol class and the data structures in the ipc namespace

#include <arpa/inet.h>      // Provides htonl() and ntohl() to convert the message length byte order to Big-Endian
#include <cctype>           // Provides std::isdigit() to check numeric characters when parsing JSON
#include <cerrno>           // Provides errno and the EINTR error code when a syscall is interrupted by a signal
#include <cstdlib>          // Provides std::strtol() to convert a numeric string to a long
#include <cstring>          // Provides string/memory manipulation functions
#include <iostream>         // Provides std::cerr to output protocol error messages
#include <sstream>          // Provides std::ostringstream to build JSON strings quickly and cleanly
#include <sys/socket.h>     // Provides send(), recv() and the MSG_NOSIGNAL flag
#include <vector>           // Provides std::vector as a buffer to read length-prefixed data

namespace ipc {

    // ==============================================================================
    // 1. DATA FRAMING LAYER (FRAMING LAYER)
    // ==============================================================================

    bool Protocol::SendAll(int sockFd, const void* buffer, size_t length) {
        // Cast to const char* to compute the byte-by-byte offset
        const char* ptr = static_cast<const char*>(buffer);
        // Count the total number of bytes successfully sent
        size_t totalSent  = 0;

        // Loop until exactly `length` bytes have been sent
        while (totalSent < length) {
            // Send the remaining part; MSG_NOSIGNAL prevents SIGPIPE from killing the process
            ssize_t sent = send(sockFd, ptr + totalSent, length - totalSent, MSG_NOSIGNAL);
            // Error when calling send()
            if(sent < 0) {
                // If temporarily interrupted by a signal -> retry the send
                if(errno == EINTR) continue;
                // Real socket error -> return false
                return false;
            }
            // The connection has been closed by the other side
            if(sent == 0) {
                return false;
            }
            // Accumulate the number of bytes sent
            totalSent = totalSent + static_cast<size_t>(sent);
        }
        return true;    // All `length` bytes have been sent
    }

    bool Protocol::RecvAll(int sockFd, void* buffer, size_t length) {
        // Cast to char* to write the received data into the buffer
        char* ptr = static_cast<char*>(buffer);

        // Count the total number of bytes read from the socket
        size_t totalReceived = 0;

        // Loop until exactly `length` bytes have been received
        while(totalReceived < length) {
            // Read the missing part
            ssize_t received = recv(sockFd, ptr + totalReceived, length - totalReceived, 0);
            // Error when calling recv() (including timeout if SO_RCVTIMEO is configured)
            if(received < 0) {
                // If temporarily interrupted by a signal -> keep reading
                if(errno == EINTR) continue;
                // Socket error or timeout -> return false
                return false;
            }
            // The other side closed the connection cleanly (EOF) before enough bytes arrived
            if(received == 0) {
                return false;
            }
            // Accumulate the number of bytes read
            totalReceived += static_cast<size_t>(received);
        }
        // Exactly `length` bytes have been received
        return true;
    }

    bool Protocol::SendMessage(int sockFd, const std::string& jsonPayload) {
        // Check that the socket fd is valid and the JSON string is not empty
        if(sockFd < 0 || jsonPayload.empty())
        {
            return false;
        }
        // Reject messages exceeding the 1 MB limit
        if(jsonPayload.size() > MAX_MESSAGE_SIZE) {
            std::cerr << "[Protocol Error] Message size exceeds the allowed limit!\n";
            return false;
        }

        // Convert the payload length to Big-Endian (4 bytes)
        uint32_t netLength = htonl(static_cast<u_int32_t>(jsonPayload.size()));

        // Send the 4-byte length header first
        if (!SendAll(sockFd, &netLength, sizeof(netLength))) {
            return false;
        }
        // Send the entire JSON content right after the header
        return SendAll(sockFd, jsonPayload.data(), jsonPayload.size());
    }

    bool Protocol::ReceiveMessage(int sockFd, std::string& outJsonPayload) {
        // Check that the socket fd is valid
        if(sockFd < 0 ){
            return false;
        }

        // Variable holding the 4-byte length header from the socket
        uint32_t netLength = 0;
        // Read all 4 bytes of the length header
        if (!RecvAll(sockFd, &netLength, sizeof(netLength))) {
            return false;
        }

        // Convert the length from Big-Endian to the current machine's byte order
        uint32_t payloadLength = ntohl(netLength);
        // Reject a length of 0 or exceeding 1 MB
        if(payloadLength == 0 || payloadLength > MAX_MESSAGE_SIZE) {
            std::cerr << "[Protocol Error] Invalid message length: " << payloadLength << "\n";
            return false;
        }

        // Allocate a buffer exactly the size of the payload to receive
        std::vector<char> buffer(payloadLength);
        // Read exactly `payloadLength` bytes of JSON
        if(!RecvAll(sockFd, buffer.data(), payloadLength)) {
            return false;
        }

        // Store the received JSON content into the output string
        outJsonPayload.assign(buffer.begin(), buffer.end());
        return true;
    }

    // ==============================================================================
    // 2. SERIALIZATION & DESERIALIZATION LAYER (JSON)
    // ==============================================================================

    // Create a string of the form {"type":"<type>"}
    std::string Protocol::CreateRequest(const std::string& type) {
        // JSON request string builder
        std::ostringstream oss;
        // Create a string of the form {"type":"<type>"}
        oss << R"({"type":")" << type << R"("})";
        return oss.str();
    }

    // Create the request {"type":"get_status"}
    std::string Protocol::CreateGetStatusRequest() {
        return CreateRequest("get_status");
    }

    // Create the request {"type":"get_processes"} for Task 7
    std::string Protocol::CreateGetProcessesRequest() {
        return CreateRequest("get_processes");
    }

    // Server: read the value of the "type" field from the JSON request (e.g., "get_status" or "get_processes")
    std::string Protocol::ParseRequestType(const std::string& jsonRequest) {
        // The field name to look for in the JSON request
        const std::string key = "\"type\"";
        // Find the position where "type" appears
        size_t keyPos = jsonRequest.find(key);
        // No "type" field -> return an empty string
        if(keyPos == std::string::npos) {
             return "";
        }
        // Find the ':' after "type"
        size_t colonPos = jsonRequest.find(':', keyPos + key.length());
        if(colonPos == std::string::npos) {
            return "";
        }
        // Find the opening '"' of the string value
        size_t quoteStart = jsonRequest.find('"', colonPos + 1);
        if(quoteStart == std::string::npos) {
            return "";
        }
        // Find the closing '"' of the string value
        size_t quoteEnd = jsonRequest.find('"', quoteStart + 1);
        if(quoteEnd == std::string::npos) {
            return "";
        }
        // Extract the command name between the two double quotes
        return jsonRequest.substr(quoteStart + 1, quoteEnd - quoteStart - 1);
    }

    // Server -> Client: convert StatusPayload into a JSON response string
    std::string Protocol::CreateStatusResponse(const StatusPayload& status) {
        // JSON response string builder for the overall metrics
        std::ostringstream oss;
        oss << "{"
            << "\"cpu\":" << status.cpu << ","
            << "\"memory\":" << status.memory << ","
            << "\"disk\":" << status.disk << ","
            << "\"processCount\":" << status.processCount
            << "}";
        return oss.str();
    }

namespace {
// Read a floating-point value by key name from the StatusPayload JSON string
bool ExtractNumberField(const std::string& json, const std::string& key, double& outValue) {
    // Build the field name pattern of the form `"key"`
    std::string searchKey = "\"" + key + "\"";
    // Find the position where the key appears
    size_t keyPos = json.find(searchKey);
    if(keyPos == std::string::npos) {
        return false;
    }
    // Find the ':' after the key
    size_t colonPos = json.find(':', keyPos + searchKey.length());
    if(colonPos == std::string::npos) {
        return false;
    }
    // Skip whitespace after the ':'
    size_t valStart = json.find_first_not_of(" \t\n\r", colonPos + 1);
    if(valStart == std::string::npos) {
        return false;
    }
    try {
        // Convert the numeric value to a double
        outValue = std::stod(json.substr(valStart));
        return true;
    } catch (...) {
        // Return false if a valid number cannot be parsed
        return false;
    }
}


// Escape special characters (", \, \n, \r, \t) so process names don't break the JSON structure
std::string EscapeForJson(const std::string& s) {
    std::string out;                    // Resulting string after escaping
    out.reserve(s.size());              // Reserve at least the minimum capacity to reduce reallocations
    for (char c : s) { // Iterate over each character of the original string
        if (c == '"' || c == '\\') {    // Escape double quotes and backslashes
            out.push_back('\\');
            out.push_back(c);
        } else if (c == '\n') {         // Normalize the newline character to \n
            out += "\\n";
        } else if (c == '\r') {         // Normalize the \r character
            out += "\\r";
        } else if (c == '\t') {         // Normalize the tab character to \t
            out += "\\t";
        } else if (static_cast<unsigned char>(c) >= 0x20) {     // Keep only printable characters
            out.push_back(c);
        }
    }
    return out;
}

// Read a string value ("key":"value") inside a single process's JSON object
bool ExtractJsonStringInItem(const std::string& item, const std::string& key, std::string& outVal) {
    // Field name pattern of the form "name" or "state"
    const std::string k = "\"" + key + "\"";
    // Find the key's position in the object
    size_t kPos = item.find(k);
    if (kPos == std::string::npos) {
        return false;
    }
    // Find the ':' after the key name
    size_t cPos = item.find(':', kPos + k.size());
    if (cPos == std::string::npos) {
        return  false;
    }
    // Find the opening '"' of the string value
    size_t qStart = item.find('"', cPos + 1);
    if (qStart == std::string::npos) {
        return false;
    }
    // Clear the old data before writing the new value
    outVal.clear();

    // Scan each character inside the double quotes
    for (size_t i = qStart + 1; i < item.size(); ++i) {
        char c = item[i];
        // Decode common escape character pairs
        if (c == '\\' && i + 1 < item.size()) {
            char next = item[++i];
            if (next == 'n') outVal.push_back('\n');
            else if (next == 'r') outVal.push_back('\r');
            else if (next == 't') outVal.push_back('\t');
            else outVal.push_back(next);
        } else if (c == '"') {
            // Hit the closing '"' of the string -> return true
            return true;
        } else {
            // Add a normal character to the result
            outVal.push_back(c);
        }
    }
    // No closing '"' found -> malformed JSON string
    return false;
}

} // namespace 

// Client: convert the JSON response string into a StatusPayload struct
bool Protocol::ParseStatusRespone(const std::string& jsonResponse, StatusPayload& outStatus) {
    // Check that the string starts with '{'
    if(jsonResponse.empty() || jsonResponse.front()!= '{') {
        return false;
    }

    double cpu = 0.0 ;
    double memory = 0.0;
    double disk = 0.0;
    double procCount = 0.0;

    // Read all 4 required fields of StatusPayload
     if (!ExtractNumberField(jsonResponse, "cpu", cpu) || 
            !ExtractNumberField(jsonResponse, "memory", memory) ||
            !ExtractNumberField(jsonResponse, "disk", disk) ||
            !ExtractNumberField(jsonResponse, "processCount", procCount)) {
            return false;
        }
    
    // Assign the successfully parsed values
    outStatus.cpu = cpu;
    outStatus.memory = memory;
    outStatus.disk = disk;
    outStatus.processCount = static_cast<int>(procCount);
    return true;
}

// Server -> Client: convert the process list into a JSON array string
std::string Protocol::CreateProcessesResponse(const std::vector<ProcessEntry>& processes) {
    // JSON string builder for the array of processes
    std::ostringstream oss;
    // Open the JSON array
    oss << "[";
    // Iterate over each process in the list
    for (size_t i = 0; i < processes.size(); ++i) {
        // Add a comma between process objects
        if (i > 0) oss << ",";
        oss << "{\"pid\":" << processes[i].pid // Write the integer pid field
                << ",\"name\":\"" << EscapeForJson(processes[i].name) << "\"" // Write the escaped process name
                << ",\"state\":\"" << EscapeForJson(processes[i].state) << "\"}"; // Write the process state
    }
    // Close the JSON array
    oss << "]";
    // Return the complete JSON string
    return oss.str();
}

// Client: convert the JSON array string into std::vector<ProcessEntry>
bool Protocol::ParseProcessesResponse(const std::string& jsonResponse, std::vector<ProcessEntry>& outProcesses) {
        outProcesses.clear(); // Clear the old list before writing new data
        size_t pos = jsonResponse.find('['); // Find the opening '[' of the array
        if (pos == std::string::npos) return false; // Missing '[' -> malformed JSON array

        size_t closeBracket = jsonResponse.rfind(']'); // Find the closing ']' at the end of the string
        if (closeBracket == std::string::npos || closeBracket < pos) return false; // Missing ']' or wrong order -> malformed JSON

        while (pos < closeBracket) { // Scan each `{...}` object inside the `[ ... ]` array
            size_t objStart = jsonResponse.find('{', pos); // Find the '{' opening the next process object
            if (objStart == std::string::npos || objStart >= closeBracket) break; // No more objects -> exit the loop

            size_t objEnd = jsonResponse.find('}', objStart + 1); // Find the '}' closing the current process object
            if (objEnd == std::string::npos || objEnd >= closeBracket) return false; // Missing '}' -> malformed JSON

            std::string item = jsonResponse.substr(objStart, objEnd - objStart + 1); // Extract the string of a single process object
            ProcessEntry entry; // Create a temporary process record

            size_t pidKey = item.find("\"pid\""); // Find the position of the `"pid"` key
            if (pidKey != std::string::npos) {
                size_t colon = item.find(':', pidKey + 5); // Find the ':' after `"pid"`
                if (colon != std::string::npos) {
                    size_t numStart = colon + 1;
                    while (numStart < item.size() && // Skip whitespace or characters that are not part of an integer
                           !std::isdigit(static_cast<unsigned char>(item[numStart])) &&
                           item[numStart] != '-') {
                        ++numStart;
                    }
                    char* endPtr = nullptr;
                    long val = std::strtol(item.c_str() + numStart, &endPtr, 10); // Read the PID value as an integer
                    if (endPtr != item.c_str() + numStart) { // Confirm at least one digit was read
                        entry.pid = static_cast<int>(val);
                    }
                }
            }

            if (entry.pid > 0 && // Only add valid records with PID > 0, and valid name and state
                ExtractJsonStringInItem(item, "name", entry.name) &&
                ExtractJsonStringInItem(item, "state", entry.state)) {
                outProcesses.push_back(std::move(entry)); // Add the process to the output list
            }

            pos = objEnd + 1; // Move the scan position to after the current '}'
        }

        return true; // Successfully parsed the entire process array
    }


} // namespace ipc