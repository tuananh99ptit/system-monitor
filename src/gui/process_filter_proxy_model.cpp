#include "process_filter_proxy_model.h"     // Declares the ProcessFilterProxyModel class

#include <QAbstractItemModel>               // Access sourceModel()->index(...) and data(...)
#include <QModelIndex>                      // Represents row/column indices in the source model

ProcessFilterProxyModel::ProcessFilterProxyModel(QObject* parent)
    : QSortFilterProxyModel(parent) {       // Call the base QSortFilterProxyModel constructor
    setSortCaseSensitivity(Qt::CaseInsensitive); // Sort strings case-insensitively
}

void ProcessFilterProxyModel::setSearchQuery(const QString& query) {
    const QString trimmed = query.trimmed();    // Strip leading/trailing whitespace from the keyword
    if (searchQuery_ == trimmed) {              // No change -> no need to recompute the filter
        return;
    }
    searchQuery_ = trimmed;                     // Store the new search keyword
    invalidateFilter();                         // Ask the proxy to re-evaluate rows against the new filter condition
}

void ProcessFilterProxyModel::setStateFilter(const QString& state) {
    const QString normalized = state.trimmed().isEmpty() ? QStringLiteral("ALL") : state.trimmed();     // Normalize the state
    if (stateFilter_ == normalized) {                                                                   // No change -> skip
        return;
    }
    stateFilter_ = normalized;                                                                          // Store the new filter state
    invalidateFilter();                                                                                 // Refresh the displayed list
}

bool ProcessFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const {
    QAbstractItemModel* src = sourceModel(); // Get the pointer to the original ProcessModel
    if (!src) {                              // If no source model is attached, accept by default
        return true;
    }

    const QModelIndex pidIdx = src->index(sourceRow, 0, sourceParent);   // Index of column 0: PID
    const QModelIndex nameIdx = src->index(sourceRow, 1, sourceParent);  // Index of column 1: NAME
    const QModelIndex stateIdx = src->index(sourceRow, 2, sourceParent); // Index of column 2: STATE

    const QString pidText = src->data(pidIdx, Qt::DisplayRole).toString();     // The process's PID string
    const QString nameText = src->data(nameIdx, Qt::DisplayRole).toString();   // The process name
    const QString stateText = src->data(stateIdx, Qt::DisplayRole).toString(); // The process state

    // 1. Check the state filter (if not "ALL", the state must match exactly)
    if (stateFilter_.compare(QStringLiteral("ALL"), Qt::CaseInsensitive) != 0) {
        if (stateText.compare(stateFilter_, Qt::CaseInsensitive) != 0) {
            return false; // State doesn't match -> hide this row from the view
        }
    }

    // 2. Check the search keyword (partial match on NAME or PID)
    if (!searchQuery_.isEmpty()) {
        const bool matchName = nameText.contains(searchQuery_, Qt::CaseInsensitive);
        const bool matchPid = pidText.contains(searchQuery_, Qt::CaseInsensitive);
        if (!matchName && !matchPid) {
            return false; // Matches neither name nor PID -> hide this row
        }
    }

    return true; // Satisfies both the state filter and the search keyword
}

bool ProcessFilterProxyModel::lessThan(const QModelIndex& sourceLeft, const QModelIndex& sourceRight) const {
    if (sourceLeft.column() == 0 && sourceRight.column() == 0) { // Column 0 is PID: compare as integers instead of strings
        bool okLeft = false;
        bool okRight = false;
        const int leftPid = sourceModel()->data(sourceLeft, Qt::DisplayRole).toInt(&okLeft);
        const int rightPid = sourceModel()->data(sourceRight, Qt::DisplayRole).toInt(&okRight);
        if (okLeft && okRight) {
            return leftPid < rightPid;
        }
    }
    return QSortFilterProxyModel::lessThan(sourceLeft, sourceRight); // Other columns use the default comparison logic
}