#pragma once // Ensures the header file is included only once per translation unit

#include <QDialog>   // Base class for modal/modeless dialogs in Qt
#include <QMetaType> // Supports registering custom data types for Qt's meta-object system
#include <QString>   // Standard Qt string type

// Forward declarations of widgets to reduce header dependencies
class QCheckBox;
class QComboBox;
class QLineEdit;
class QPushButton;
class QSpinBox;

// Data structure encapsulating all application configuration parameters
struct AppSettings {
    // Data refresh interval (default 1000 ms)
    int refreshIntervalMs = 1000;

    // Color theme ("dark" or "light")
    QString theme = QStringLiteral("dark");

    // Unix Domain Socket path
    QString socketPath = QStringLiteral("/tmp/system_monitor.sock");

    // Automatically connect to the service when the app starts
    bool autoConnect = true;
};

// Registers AppSettings with QMetaType so it can be passed through Signal/Slot (including QueuedConnection)
Q_DECLARE_METATYPE(AppSettings)

// User configuration dialog using QSettings for persistent storage
class SettingsDialog : public QDialog {
    Q_OBJECT // Enables Qt's Signal/Slot mechanism (no semicolon after this macro)

public:
    // Initializes the Settings dialog with an optional parent widget
    explicit SettingsDialog(QWidget* parent = nullptr);

    // Static utility function to quickly read the current configuration from QSettings anywhere (e.g., MainWindow)
    static AppSettings loadFromStorage();

signals:
    // Emits a signal with the new configuration set whenever the user successfully clicks Save
    void settingsApplied(const AppSettings& newSettings);

private slots:
    // Handles the event when the user clicks the Save button: saves to QSettings and emits the signal
    void onSaveClicked();

private:
    // Builds the form UI layout and the Save / Cancel buttons
    void setupUi();

    // Loads values from QSettings and displays them on the dialog controls
    void loadSettingsToUi();

    // Numeric input for selecting the refresh interval (ms)
    QSpinBox* refreshSpinBox_ = nullptr;

    // Selection box for the theme (Dark / Light)
    QComboBox* themeComboBox_ = nullptr;

    // Input field for the Unix Socket file path
    QLineEdit* socketPathEdit_ = nullptr;

    // Checkbox to enable/disable automatic connection
    QCheckBox* autoConnectCheckBox_ = nullptr;

    // Button to save the configuration
    QPushButton* saveButton_ = nullptr;

    // Button to cancel the changes
    QPushButton* cancelButton_ = nullptr;
};