#pragma once
#include <QWidget>      // Base class for the toolbar widget in the Qt GUI

// Forward declaration of the QPushButton class to reduce header dependencies
class QPushButton;

class TopToolbar : public QWidget {
    // Enables the Meta-Object system to declare signals and use connect()
    Q_OBJECT

public:
    // Initializes the toolbar along with the Refresh and Settings buttons
    explicit TopToolbar(QWidget* parent = nullptr);

signals:
    // Signal emitted when the user clicks the Refresh button
    void refreshClicked();

    // Signal emitted when the user clicks the Settings button to open the configuration dialog
    void settingsClicked();

private:
    // Pointer holding the Refresh button on the toolbar
    QPushButton* refreshButton_ = nullptr;

    // Pointer holding the Settings button on the toolbar
    QPushButton* settingsButton_ = nullptr;
};