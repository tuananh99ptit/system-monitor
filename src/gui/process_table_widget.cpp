// src/gui/process_table_widget.cpp
#include "process_table_widget.h"           // Declares the ProcessTableWidget class and the ProcessInfo struct
#include "process_filter_proxy_model.h"     // Declares the ProcessFilterProxyModel filter/search/sort class
#include "process_model.h"                  // Declares the ProcessModel class inheriting from QAbstractTableModel

#include <QAbstractItemView>                // Provides the SelectionBehavior and EditTriggers enums
#include <QComboBox>                        // Dropdown for selecting the state filter (ALL, RUN, SLEEP, I)
#include <QHBoxLayout>                      // Arranges the search/filter bar horizontally and the two views side by side
#include <QHeaderView>                      // Configures the QTableView header
#include <QLabel>                           // Label describing the filter/search fields
#include <QLineEdit>                        // Input field for the search keyword
#include <QListView>                        // Second view displaying a compact list of the same data
#include <QScrollBar>                       // Preserves the vertical scroll position when updating data
#include <QTableView>                       // Main view displaying the 3-column table
#include <QVBoxLayout>                      // Arranges the vertical layout for the whole widget

ProcessTableWidget::ProcessTableWidget(QWidget* parent)
    : QWidget(parent) { // Call the base QWidget constructor and assign parent

    model_ = new ProcessModel(this);              // Create the ProcessModel (single source of data)
    proxy_ = new ProcessFilterProxyModel(this);   // Create the proxy sitting between the model and the views
    proxy_->setSourceModel(model_);               // Attach ProcessModel to the proxy

    // Search + Filter control bar on top
    auto* filterLayout = new QHBoxLayout();
    auto* searchLabel = new QLabel(QStringLiteral("Search:"), this);
    searchEdit_ = new QLineEdit(this);
    searchEdit_->setPlaceholderText(QStringLiteral("Search by NAME or PID..."));
    searchEdit_->setClearButtonEnabled(true);

    auto* stateLabel = new QLabel(QStringLiteral("State:"), this);
    stateCombo_ = new QComboBox(this);
    stateCombo_->addItems({
    QStringLiteral("ALL"),
    QStringLiteral("RUN"),
    QStringLiteral("SLEEP"),
    QStringLiteral("DISK_SLEEP"),
    QStringLiteral("IDLE"),
    QStringLiteral("ZOMBIE"),
    QStringLiteral("STOP")
});

    filterLayout->addWidget(searchLabel);
    filterLayout->addWidget(searchEdit_, 1);
    filterLayout->addWidget(stateLabel);
    filterLayout->addWidget(stateCombo_);

    // View 1: main QTableView displaying PID | NAME | STATE and supporting sorting by column
    tableView_ = new QTableView(this);
    tableView_->setModel(proxy_);
    tableView_->setSortingEnabled(true);
    tableView_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableView_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView_->setAlternatingRowColors(true);
    tableView_->horizontalHeader()->setStretchLastSection(true);

    // View 2: secondary QListView sharing the same proxy/model (demonstrates 1 model -> multiple views)
    compactListView_ = new QListView(this);
    compactListView_->setModel(proxy_);
    compactListView_->setModelColumn(1); // Display the NAME column on the list view, synced with the same filter & sort
    compactListView_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    compactListView_->setAlternatingRowColors(true);
    compactListView_->setMaximumWidth(220);

    // Place the QTableView and QListView side by side to show both views updating together with Search/Filter/Sort
    auto* viewsLayout = new QHBoxLayout();
    viewsLayout->addWidget(tableView_, 3);
    viewsLayout->addWidget(compactListView_, 1);

    // Connect the search typing and state-change events to the proxy
    connect(searchEdit_, &QLineEdit::textChanged, proxy_, &ProcessFilterProxyModel::setSearchQuery);
    connect(stateCombo_, &QComboBox::currentTextChanged, proxy_, &ProcessFilterProxyModel::setStateFilter);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(filterLayout);
    mainLayout->addLayout(viewsLayout, 1);
    setLayout(mainLayout);
}

void ProcessTableWidget::updateProcesses(const std::vector<ProcessInfo>& processes) {
    QScrollBar* vBar = tableView_->verticalScrollBar();    // Get the vertical scrollbar of the main table
    const int savedScrollPos = vBar ? vBar->value() : 0;    // Save the scroll position before updating data

    model_->updateProcesses(processes); // Update the data in ProcessModel; the proxy + both views update automatically

    if (vBar) { 
        // Restore the vertical scroll position so it doesn't jump back to the top while viewing
        vBar->setValue(savedScrollPos);
    }
}