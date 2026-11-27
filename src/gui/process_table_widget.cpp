#include "process_table_widget.h" // Declares the ProcessTableWidget class and the ProcessInfo struct

#include <QHeaderView>       // Controls the table's column/row header bar (e.g., stretching the last column)
#include <QScrollBar>        // Controls the vertical/horizontal scrollbar to preserve scroll position when updating the table
#include <QString>           // Qt's standard string type
#include <QStringList>       // List of QString used to set the column header names
#include <QTableWidget>      // Table widget displaying data in rows and columns
#include <QTableWidgetItem>  // Represents each data cell inside QTableWidget
#include <QVBoxLayout>       // Layout arranging child widgets vertically

ProcessTableWidget::ProcessTableWidget(QWidget* parent)
    : QWidget(parent) { // Call the base QWidget constructor and assign parent so Qt manages the lifetime
    table_ = new QTableWidget(this); // Create the QTableWidget, passing this as parent so memory is freed automatically
    table_->setColumnCount(3);       // Configure the table to have 3 data columns (columns 0, 1, 2)

    table_->setHorizontalHeaderLabels(QStringList{
        QStringLiteral("PID"),       // Column 0: process ID
        QStringLiteral("NAME"),      // Column 1: process name
        QStringLiteral("STATE")});   // Column 2: process state (RUN, SLEEP, ZOMBIE...)

    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);  // Disable direct editing of cell content in the table
    table_->setSelectionBehavior(QAbstractItemView::SelectRows); // When clicking a cell, select the entire row instead of individual cells
    table_->setAlternatingRowColors(true);                       // Enable alternating background colors between rows for readability
    table_->horizontalHeader()->setStretchLastSection(true);     // Stretch the last column (STATE) to fill the remaining horizontal space

    auto* layout = new QVBoxLayout(this); // Create a vertical layout attached to ProcessTableWidget
    layout->addWidget(table_);            // Place the QTableWidget into the vertical layout
    setLayout(layout);                    // Apply the layout to the current widget
}

void ProcessTableWidget::updateProcesses(const std::vector<ProcessInfo>& processes) {
    QScrollBar* vBar = table_->verticalScrollBar();           // Get the pointer to the table's vertical scrollbar
    const int savedScrollPos = vBar ? vBar->value() : 0;      // Save the current scroll position before clearing and reloading rows

    table_->setUpdatesEnabled(false); // Temporarily disable UI repainting when adding many rows to avoid flicker/jitter
    table_->setRowCount(0);           // Clear all old rows before populating the new list (avoid accumulating rows)

    for (int row = 0; row < static_cast<int>(processes.size()); ++row) { // Iterate over each process by row index
        const ProcessInfo& proc = processes[static_cast<size_t>(row)]; // Get a reference to the current process element
        table_->insertRow(row); // Insert a new empty row at position `row`

        // Create the column 0 item (PID), convert int to QString, and right-align for easier numeric comparison
        auto* pidItem = new QTableWidgetItem(QString::number(proc.pid));
        pidItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        table_->setItem(row, 0, pidItem); // Attach the PID item to the cell (row, column 0); QTableWidget takes ownership of the item

        // Create the column 1 item (NAME) from std::string to QString and place it in the cell (row, column 1)
        table_->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(proc.name)));

        // Create the column 2 item (STATE) from std::string to QString and place it in the cell (row, column 2)
        table_->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(proc.state)));
    }

    table_->setUpdatesEnabled(true); // Re-enable UI repainting after all rows have been populated

    if (vBar) { // Restore the vertical scrollbar position so the user isn't jerked back to the top of the table while viewing the middle of the list
        vBar->setValue(savedScrollPos);
    }
}