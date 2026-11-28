#pragma once 

#include "process_table_widget.h"       // Defines the ProcessInfo struct (pid, name, state) used at the GUI layer
#include <QAbstractTableModel>          // Qt's Model/View base class for two-dimensional table data
#include <QModelIndex>                  // Represents the (row, column) index when a View queries data from the Model
#include <QVariant>                     // Qt's variant data type returned to the View for each role
#include <Qt>                           // Provides Qt::ItemDataRole (DisplayRole, TextAlignmentRole...)
#include <vector>                       // Provides std::vector holding the ProcessInfo list

// Model owning and managing the process data; completely decoupled from the display widget (QTableView)
class ProcessModel:public QAbstractTableModel  {
    Q_OBJECT;                           // Enable Qt's Meta-Object system for Model/View
public:
    // Initialize ProcessModel with a parent QObject so Qt frees it automatically when the parent is destroyed
    explicit ProcessModel(QObject* parent = nullptr);

    // Return the total number of rows currently in the table (= number of stored processes)
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;

    // Return the fixed number of columns of the process table: 3 columns (PID, NAME, STATE)
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;

    // Return the value of the cell at index.row(), index.column() for each display role
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    // Return the column header names ("PID", "NAME", "STATE") for the QTableView's horizontal header
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    // Update the new process list and notify the Views attached to this model to refresh
    void updateProcesses(const std::vector<ProcessInfo>& processes);

private:
    // The process data source directly owned by ProcessModel
    std::vector<ProcessInfo> processList_;
};