#pragma once

#include <QDialog>
#include <QString>

// Forward-declare the Settings dialog controls to reduce compile time.
class QCheckBox;
class QComboBox;
class QLineEdit;
class QSpinBox;

// Structure holding all application settings read/written via QSettings.
struct AppSettings {
    int refreshIntervalMs = 2000;                      // Data refresh interval (ms)
    QString theme = QStringLiteral("dark");            // "dark" or "light" theme
    bool autoConnect = true;                           // Auto-connect Hybrid D-Bus when the app starts
    QString homeUrl = QStringLiteral("https://example.com/"); // [NEW - Task 5] Browser tab home page
};

class SettingsDialog : public QDialog {
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget* parent = nullptr);
    ~SettingsDialog() override = default;

    // Static read/write config functions shared by MainWindow and SettingsDialog.
    static AppSettings loadFromStorage();
    static void saveToStorage(const AppSettings& settings);

signals:
    // Emitted to MainWindow as soon as the user clicks Save.
    void settingsApplied(const AppSettings& newSettings);

private slots:
    void onSaveClicked();

private:
    QSpinBox* refreshIntervalSpin_ = nullptr; // Refresh interval selector (500–10000 ms)
    QComboBox* themeCombo_ = nullptr;         // Dark / Light theme dropdown
    QCheckBox* autoConnectCheck_ = nullptr;   // Toggle for auto-connecting D-Bus on startup
    QLineEdit* homeUrlEdit_ = nullptr;        // [NEW - Task 5] Home URL input for the Browser tab
};