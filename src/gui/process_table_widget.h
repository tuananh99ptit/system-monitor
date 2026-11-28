// src/gui/process_table_widget.h
#pragma once // Prevent duplicate inclusion of process_table_widget.h

#include <QString> // Qt's string type
#include <QWidget> // Qt's base widget class
#include <string>  // Provides std::string for the ProcessInfo struct
#include <vector>  // Provides std::vector for the ProcessInfo list

class QComboBox;              // State filter selector (ALL, RUN, SLEEP, I...)
class QLineEdit;              // Input field for the search keyword by name or PID
class QListView;              // Second view sharing the model/proxy to demonstrate multiple views
class QTableView;             // Main table view (PID, NAME, STATE)
class ProcessModel;           // Model owning the original process data
class ProcessFilterProxyModel; // Proxy handling search, filter and sort on the model

// Process data struct at the GUI layer (PID, process name, state)
struct ProcessInfo {
    int pid = 0;       // Process ID
    std::string name;  // Process name
    std::string state; // Process state (RUN, SLEEP, ZOMBIE, IDLE)
};

// Widget managing Search + Filter + Sort and displaying multiple Views on the same ProcessModel
class ProcessTableWidget : public QWidget {
    Q_OBJECT // Enable Qt's Meta-Object system

public:
    // Initialize the widget consisting of a Search/Filter bar, a main QTableView, and a secondary QListView sharing the model
    explicit ProcessTableWidget(QWidget* parent = nullptr);

    // Push the new process list into ProcessModel (all Views attached to the model/proxy sync automatically)
    void updateProcesses(const std::vector<ProcessInfo>& processes);

private:
    ProcessModel* model_ = nullptr;              // The single model holding and managing the process data
    ProcessFilterProxyModel* proxy_ = nullptr;   // Proxy for filter/search/sort without changing the source data
    QLineEdit* searchEdit_ = nullptr;            // Input field for the search keyword by NAME or PID
    QComboBox* stateCombo_ = nullptr;            // Selector for filtering by STATE (ALL / RUN / SLEEP / I)
    QTableView* tableView_ = nullptr;            // View 1: detailed table (PID, NAME, STATE)
    QListView* compactListView_ = nullptr;       // View 2: compact list sharing data from the proxy/model
};