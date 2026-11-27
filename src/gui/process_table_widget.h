#pragma once // Prevent this header from being included multiple times in the same translation unit

#include <QWidget> // Base class for all GUI widgets in Qt Widgets
#include <string>  // Provides std::string for process name and state
#include <vector>  // Provides std::vector for the returned process list

class QTableWidget; // Forward declaration to reduce header dependencies and speed up builds

// Data structure representing a single process displayed in the UI table
struct ProcessInfo {
    int pid = 0;        // Process identifier (Process ID), defaults to 0
    std::string name;   // Process name (e.g., systemd, chrome, vscode)
    std::string state;  // Process state (e.g., RUN, SLEEP, ZOMBIE)
};

// Custom widget wrapping QTableWidget to display the process list as a table (PID | NAME | STATE)
class ProcessTableWidget : public QWidget {
    Q_OBJECT // Enable Qt's Meta-Object system to support the signals/slots mechanism

public:
    explicit ProcessTableWidget(QWidget* parent = nullptr); // Constructor initializing a 3-column table; explicit avoids implicit conversions
    ~ProcessTableWidget() override = default;               // Default destructor, explicitly overriding QWidget's virtual destructor

public slots:
    // Slot receives the new process list and updates the QTableWidget on the GUI thread
    void updateProcesses(const std::vector<ProcessInfo>& processes);

private:
    QTableWidget* table_ = nullptr; // Pointer managing the row/column data table, initialized to nullptr for safety
};