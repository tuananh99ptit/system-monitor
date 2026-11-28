#include "process_model.h" // Declares the ProcessModel class and the ProcessInfo struct
#include <QString>         // Converts std::string to QString for the View to display

// Initialize the parent QAbstractTableModel class with the passed-in parent
ProcessModel::ProcessModel(QObject* parent)
    : QAbstractTableModel(parent) {}

// Return the total number of rows currently in the table (= number of stored processes)
int ProcessModel::rowCount(const QModelIndex& parent) const {
    // A flat table has no parent-child tree structure, so any valid parent has 0 child rows
    if (parent.isValid()) {
        return 0;
    }
    // Return the current number of processes
    return static_cast<int>(processList_.size());
}

// Return the fixed number of columns of the process table: 3 columns (PID, NAME, STATE)
int ProcessModel::columnCount(const QModelIndex& parent) const {
    // A flat table has no child columns under a valid item
    if (parent.isValid()) {
        return 0;
    }
    // Column 0: PID, Column 1: NAME, Column 2: STATE
    return 3;
}

// Return the value of the cell at index.row(), index.column() for each display role
QVariant ProcessModel::data(const QModelIndex& index, int role) const {
    // Check that the model index is valid before reading data
    if (!index.isValid()) {
        return {};
    }

    const int row = index.row();    // Current row index
    const int col = index.column(); // Current column index

    // Prevent out-of-bounds array access
    if (row < 0 || row >= static_cast<int>(processList_.size()) || col < 0 || col >= 3) {
        return {};
    }

    // Reference to the process at row `row`
    const ProcessInfo& proc = processList_[static_cast<size_t>(row)];

    // Set the alignment for each column when the View paints the cell
    if (role == Qt::TextAlignmentRole) {
        // PID column right-aligned + vertically centered for clear numeric comparison
        if (col == 0) {
            return QVariant::fromValue(static_cast<int>(Qt::AlignRight | Qt::AlignVCenter));
        }
        // NAME and STATE columns left-aligned + vertically centered
        return QVariant::fromValue(static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter));
    }

    // Secondary role used for the second view (e.g., QListView summarizing one line per process)
    if (role == Qt::UserRole) {
        return QStringLiteral("#%1  %2  (%3)")
            .arg(proc.pid)
            .arg(QString::fromStdString(proc.name))
            .arg(QString::fromStdString(proc.state));
    }

    // Only return the main display content when the role is DisplayRole
    if (role != Qt::DisplayRole) {
        return {};
    }

    // Return the data corresponding to each column
    switch (col) {
        case 0:
            // PID as an integer so the proxy model can sort by numeric value
            return proc.pid;
        case 1:
            // Process name
            return QString::fromStdString(proc.name);
        case 2:
            // Process state (RUN, SLEEP, ZOMBIE, I...)
            return QString::fromStdString(proc.state);
        default:
            return {};
    }
}

// Return the column header names for the View's header
QVariant ProcessModel::headerData(int section, Qt::Orientation orientation, int role) const {
    // Only provide column names for the horizontal header when displaying text
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) {
        return {};
    }

    // Header name for each column
    switch (section) {
        case 0:
            return QStringLiteral("PID");
        case 1:
            return QStringLiteral("NAME");
        case 2:
            return QStringLiteral("STATE");
        default:
            return {};
    }
}

// Update the new process list and notify the Views attached to this model to refresh
void ProcessModel::updateProcesses(const std::vector<ProcessInfo>& processes) {
    // Notify the View/Proxy that the model data is about to be entirely replaced
    beginResetModel();
    // Overwrite the model with the new process list
    processList_ = processes;
    // Signal completion of the change so the View re-renders the displayed portion
    endResetModel();
}