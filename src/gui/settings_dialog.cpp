#include "settings_dialog.h"
#include "browser_storage.h" // Reuse kDefaultHomeUrl, kHomeUrlSettingsKey and normalizeUrl()

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QtGlobal> // Provides qBound()

namespace {
// Keys for storing existing settings in QSettings (adjust if your original uses different key names).
constexpr const char* kRefreshIntervalKey = "monitor/refreshIntervalMs";
constexpr const char* kThemeKey = "ui/theme";
constexpr const char* kAutoConnectKey = "monitor/autoConnect";
constexpr int kMinIntervalMs = 100;
constexpr int kMaxIntervalMs = 10000;
constexpr int kDefaultIntervalMs = 2000;
} // namespace

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(QStringLiteral("Settings"));
    setMinimumWidth(420);

    // Read the values currently stored on disk to pre-fill the UI.
    const AppSettings current = loadFromStorage();

    auto* mainLayout = new QVBoxLayout(this);
    auto* formLayout = new QFormLayout();

    // 1. Refresh interval (ms)
    refreshIntervalSpin_ = new QSpinBox(this);
    refreshIntervalSpin_->setRange(kMinIntervalMs, kMaxIntervalMs);
    refreshIntervalSpin_->setSingleStep(100);
    refreshIntervalSpin_->setSuffix(QStringLiteral(" ms"));
    refreshIntervalSpin_->setValue(current.refreshIntervalMs);
    formLayout->addRow(QStringLiteral("Refresh interval:"), refreshIntervalSpin_);

    // 2. Dark / Light theme
    themeCombo_ = new QComboBox(this);
    themeCombo_->addItem(QStringLiteral("Dark"), QStringLiteral("dark"));
    themeCombo_->addItem(QStringLiteral("Light"), QStringLiteral("light"));
    const int themeIndex = themeCombo_->findData(current.theme);
    themeCombo_->setCurrentIndex(themeIndex >= 0 ? themeIndex : 0);
    formLayout->addRow(QStringLiteral("Theme:"), themeCombo_);

    // 3. Auto-connect to D-Bus on startup
    autoConnectCheck_ = new QCheckBox(QStringLiteral("Connect automatically on startup"), this);
    autoConnectCheck_->setChecked(current.autoConnect);
    formLayout->addRow(QStringLiteral("Auto-connect:"), autoConnectCheck_);

    // 4. [NEW - Task 5] Home page for the Browser tab (shares the browser/homeUrl key with BrowserStorage)
    homeUrlEdit_ = new QLineEdit(this);
    homeUrlEdit_->setPlaceholderText(QString::fromLatin1(BrowserStorage::kDefaultHomeUrl));
    homeUrlEdit_->setClearButtonEnabled(true);
    homeUrlEdit_->setText(current.homeUrl);
    formLayout->addRow(QStringLiteral("Browser Home URL:"), homeUrlEdit_);

    // Standard Qt Save / Cancel button row
    auto* buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    if (auto* saveBtn = buttonBox->button(QDialogButtonBox::Save)) {
        saveBtn->setDefault(true);
    }

    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, this, &SettingsDialog::onSaveClicked);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

AppSettings SettingsDialog::loadFromStorage() {
    QSettings settings;
    AppSettings result;

    // Clamp the value to a valid range in case the .conf file was manually edited incorrectly.
    const int rawInterval = settings.value(QString::fromLatin1(kRefreshIntervalKey), kDefaultIntervalMs).toInt();
    result.refreshIntervalMs = qBound(kMinIntervalMs, rawInterval, kMaxIntervalMs);

    const QString savedTheme = settings.value(QString::fromLatin1(kThemeKey), QStringLiteral("dark")).toString().toLower();
    result.theme = (savedTheme == QStringLiteral("light")) ? QStringLiteral("light") : QStringLiteral("dark");

    result.autoConnect = settings.value(QString::fromLatin1(kAutoConnectKey), true).toBool();

    // [NEW - Task 5] Read the same browser/homeUrl key as BrowserStorage::homeUrl().
    const QString defaultHome = QString::fromLatin1(BrowserStorage::kDefaultHomeUrl);
    const QString savedHome = BrowserStorage::normalizeUrl(
        settings.value(QString::fromLatin1(BrowserStorage::kHomeUrlSettingsKey), defaultHome).toString()
    );
    result.homeUrl = savedHome.isEmpty() ? defaultHome : savedHome;

    return result;
}

void SettingsDialog::saveToStorage(const AppSettings& settingsData) {
    QSettings settings;

    settings.setValue(QString::fromLatin1(kRefreshIntervalKey),
                      qBound(kMinIntervalMs, settingsData.refreshIntervalMs, kMaxIntervalMs));
    settings.setValue(QString::fromLatin1(kThemeKey),
                      settingsData.theme == QStringLiteral("light") ? QStringLiteral("light") : QStringLiteral("dark"));
    settings.setValue(QString::fromLatin1(kAutoConnectKey), settingsData.autoConnect);

    // [NEW - Task 5] Normalize the URL before writing to QSettings.
    const QString defaultHome = QString::fromLatin1(BrowserStorage::kDefaultHomeUrl);
    const QString normalizedHome = BrowserStorage::normalizeUrl(settingsData.homeUrl);
    settings.setValue(QString::fromLatin1(BrowserStorage::kHomeUrlSettingsKey),
                      normalizedHome.isEmpty() ? defaultHome : normalizedHome);
}

void SettingsDialog::onSaveClicked() {
    AppSettings updated;
    updated.refreshIntervalMs = refreshIntervalSpin_->value();
    updated.theme = themeCombo_->currentData().toString();
    updated.autoConnect = autoConnectCheck_->isChecked();

    // If the user clears the Home URL field or enters an invalid value -> fall back to the safe default URL.
    const QString defaultHome = QString::fromLatin1(BrowserStorage::kDefaultHomeUrl);
    const QString normalizedHome = BrowserStorage::normalizeUrl(homeUrlEdit_->text());
    updated.homeUrl = normalizedHome.isEmpty() ? defaultHome : normalizedHome;

    saveToStorage(updated);
    emit settingsApplied(updated);
    accept();
}