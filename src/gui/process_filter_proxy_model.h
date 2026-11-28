#pragma once 
#include <QSortFilterProxyModel>            // Base class supporting filtering, searching, and sorting on a Qt Model
#include <QString>                          // Qt's string type for the search keyword and state filter

// Proxy model filtering simultaneously by keyword (NAME or PID) and state (STATE) without modifying the original ProcessModel
class ProcessFilterProxyModel : public QSortFilterProxyModel {
    Q_OBJECT // Enable Qt's Meta-Object system

public:
    // Initialize the proxy model with a parent QObject
    explicit ProcessFilterProxyModel(QObject* parent = nullptr);

    // Set the search keyword (search by process name or PID string, case-insensitive)
    void setSearchQuery(const QString& query);

    // Set the state to filter by ("ALL", "RUN", "SLEEP", "IDLE", ...)
    void setStateFilter(const QString& state);

protected:
    // Decide whether the row `sourceRow` in ProcessModel is displayed through the proxy
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

    // Compare two rows when the user clicks to sort by a column (ensures PID sorts as integers)
    bool lessThan(const QModelIndex& sourceLeft, const QModelIndex& sourceRight) const override;

private:
    // Current search keyword
    QString searchQuery_;
    // Current filter state (defaults to showing all)
    QString stateFilter_{QStringLiteral("ALL")};

};