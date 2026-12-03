#include "settings_dialog.h"
#include <QCheckBox>      // Checkbox widget for the Auto Connect option
#include <QComboBox>      // Dropdown widget for selecting the Theme
#include <QFormLayout>    // Label : Field layout, standard for the Settings dialog
#include <QHBoxLayout>    // Horizontal layout containing the Save and Cancel buttons
#include <QLineEdit>      // Text input widget for the Socket Path
#include <QPushButton>    // Push button widget
#include <QSettings>      // Qt's persistent configuration storage class
#include <QSpinBox>       // Integer input widget with up/down buttons for Refresh Interval
#include <QStringLiteral> // Optimizes QString string literals
#include <QVBoxLayout>    // Main vertical layout of the dialog

// Constants identifying the QSettings storage location (~/.config/system-monitor/monitor-gui.conf on Linux)
namespace {
    constexpr auto kOrgName = "system-monitor";
    constexpr auto kAppName = "monitor-gui";
}  // namspace

// Constructor builds the UI and loads the current configuration into the form
SettingsDialog::SettingsDialog(QWidget* parent) : QDialog(parent) {
    // Sets the dialog window title
    setWindowTitle(QStringLiteral("Settings"));
    // Sets a minimum width for readability
    setMinimumWidth(380); 
    // Initializes the widgets and layout
    setupUi();
    // Populates the UI with data from QSettings
    loadSettingsToUi();
}

// Static function reading the configuration from QSettings with safe default values
AppSettings SettingsDialog::loadFromStorage() {
    // Opens the configuration file
    QSettings settings(QString::fromLatin1(kOrgName), QString::fromLatin1(kAppName));

    // Initializes the struct with default values
    AppSettings config_;
    // Reads the interval (ms) -> 1s
    config_.refreshIntervalMs = settings.value(QStringLiteral("refresh_interval"), 1000).toInt();
    // Reads the theme
    config_.theme = settings.value(QStringLiteral("theme"), QStringLiteral("dark")).toString();
    // Reads the socket path
    config_.socketPath = settings.value(QStringLiteral("socket_path"), QStringLiteral("/tmp/system_monitor.sock")).toString();
    // Reads the auto connect flag
    config_.autoConnect = settings.value(QStringLiteral("auto_connect"), true).toBool();

    // Returns the complete configuration set
    return config_;
}

// Builds the input form UI and the control button row
void SettingsDialog::setupUi() {
    // Outer vertical layout for the entire dialog
    auto* mainLayout = new QVBoxLayout(this);
    // Two-column layout (Label - Field) for the configuration items
    auto* formLayout = new QFormLayout();

    // 1. Refresh Interval configuration (100 ms to 60000 ms, step 100 ms)
    refreshSpinBox_ = new QSpinBox(this);
    refreshSpinBox_->setRange(100, 60000);
    refreshSpinBox_->setSingleStep(100);
    refreshSpinBox_->setSuffix(QStringLiteral("ms"));
    formLayout->addRow(QStringLiteral("Refresh Interval :"), refreshSpinBox_);

    // 2. Theme configuration (Dark / Light)
    themeComboBox_ = new QComboBox(this);
    themeComboBox_->addItem(QStringLiteral("Dark"), QStringLiteral("dark"));
    themeComboBox_->addItem(QStringLiteral("Light"), QStringLiteral("light"));
    formLayout->addRow(QStringLiteral("Theme :"), themeComboBox_);

    // 3. Auto Connect configuration
    autoConnectCheckBox_ = new QCheckBox(QStringLiteral("Connect automatically on startup"), this);
    formLayout->addRow(QStringLiteral("Auto Connect :"), autoConnectCheckBox_);

    // 4. Socket Path configuration
    socketPathEdit_ = new QLineEdit(this);
    socketPathEdit_->setPlaceholderText(QStringLiteral("/tmp/system_monitor.sock"));
    formLayout->addRow(QStringLiteral("Socket Path :"), socketPathEdit_);

    // Attaches the form to the main layout
    mainLayout->addLayout(formLayout);

    // Row of Save and Cancel buttons at the bottom right
    auto* buttonLayout = new QHBoxLayout();
    // Pushes the two buttons to the right
    buttonLayout->addStretch();

    saveButton_ = new QPushButton(QStringLiteral("Save"), this);
    cancelButton_ = new QPushButton(QStringLiteral("Cancel"), this);

    buttonLayout->addWidget(saveButton_);
    buttonLayout->addWidget(cancelButton_);
    mainLayout->addLayout(buttonLayout);

    // Connects the button click events
    connect(saveButton_, &QPushButton::clicked, this, &SettingsDialog::onSaveClicked);
    connect(cancelButton_, &QPushButton::clicked, this, &QDialog::reject);
}

// Reads the current configuration and displays it in the input fields
void SettingsDialog::loadSettingsToUi() {
    // Retrieves the configuration from QSettings
    const AppSettings config_ = loadFromStorage();

    // Assigns the value to the SpinBox
    refreshSpinBox_->setValue(config_.refreshIntervalMs);

    // Finds the index corresponding to the "dark" or "light" string in the ComboBox
    const int themeIndx = themeComboBox_->findData(config_.theme);
    if(themeIndx >= 0) {
        themeComboBox_->setCurrentIndex(themeIndx);
    }

    // Assigns the checkbox state & the socket path
    autoConnectCheckBox_->setChecked(config_.autoConnect);
    socketPathEdit_->setText(config_.socketPath);
}

// Writes the UI values to QSettings, emits the update signal, and closes the dialog
void SettingsDialog::onSaveClicked() {
    // Creates a struct holding the new configuration the user just selected
    AppSettings newConfig_;
    newConfig_.refreshIntervalMs = refreshSpinBox_->value();
    newConfig_.theme = themeComboBox_->currentData().toString();
    newConfig_.autoConnect = autoConnectCheckBox_->isChecked();
    newConfig_.socketPath = socketPathEdit_->text().trimmed();

    // If the user cleared the socket path field, restore the default path
    if(newConfig_.socketPath.isEmpty()) {
        newConfig_.socketPath = QStringLiteral("/tmp/system_monitor.sock");
    }

    // Saves each Key - Value pair to QSettings
    QSettings settings(QString::fromLatin1(kOrgName), QString::fromLatin1(kAppName));
    settings.setValue(QStringLiteral("refresh_interval"), newConfig_.refreshIntervalMs);
    settings.setValue(QStringLiteral("theme"), newConfig_.theme);
    settings.setValue(QStringLiteral("auto_connect"), newConfig_.autoConnect);
    settings.setValue(QStringLiteral("socket_path"), newConfig_.socketPath);
    settings.sync(); // Forces an immediate write to disk instead of waiting for the destructor

    // Notifies MainWindow / SocketWorker to apply immediately
    emit settingsApplied(newConfig_);
    // Closes the dialog with the QDialog::Accepted result
    accept();
}