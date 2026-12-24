// Ensure the header is included only once per translation unit (.cpp).
#pragma once

// Include directly because BrowserWidget holds the storage_ member by value (RAII),
// the compiler needs the full size of the BrowserStorage class.
#include "browser_storage.h"

#include <QString>
#include <QUrl>
#include <QWidget>

// Forward-declare child widgets (only holding pointers in the .h helps reduce compile time).
class QLineEdit;
class QProgressBar;
class QPushButton;
class QWebEngineView;

class BrowserWidget : public QWidget
{
    Q_OBJECT

public:
    explicit BrowserWidget(QWidget* parent = nullptr);
    ~BrowserWidget() override = default;

    // Public API used for initialization, Home button, Bookmark/History, and SettingsDialog.
    void navigateTo(const QString& rawUrl);
    void setHomeUrl(const QString& url);
    QString homeUrl() const;

signals:
    // Emit the web page title to MainWindow so it can update the Browser tab name.
    void pageTitleChanged(const QString& title);

private slots:
    // Navigation slot group from Task 3.
    void onAddressEntered();
    void onReloadOrStopClicked();
    void onHomeClicked();

    // [NEW - Task 5] Bookmarks and History slot group on the navigation bar.
    void onToggleBookmarkClicked(); // Star button ☆ / ★ to add or remove a bookmark for the current page
    void onShowBookmarksClicked();  // Open the bookmarks.json management dialog
    void onShowHistoryClicked();    // Open the dialog to view, filter, and clear history.json

    // Slot group receiving events from QWebEngineView.
    void onUrlChanged(const QUrl& url);
    void onTitleChanged(const QString& title);
    void onLoadStarted();
    void onLoadProgress(int progress);
    void onLoadFinished(bool ok);

private:
    QUrl normalizeUrl(const QString& rawInput) const;
    void updateNavigationButtons();

    // [NEW - Task 5] Sync the ☆ / ★ icon and enabled state based on the current URL.
    void updateBookmarkButton();

    // [NEW - Task 5] Helper to get the normalized URL and current page title (avoids code duplication).
    QString currentDisplayUrl() const;
    QString currentDisplayTitle() const;

    // Navigation bar controls from Task 3.
    QPushButton* backBtn_{nullptr};      // Back button (←)
    QPushButton* forwardBtn_{nullptr};   // Forward button (→)
    QPushButton* reloadBtn_{nullptr};    // Reload button (↻) or Stop button (✕)
    QPushButton* homeBtn_{nullptr};      // Home button (Home)
    QLineEdit* addressBar_{nullptr};     // URL input and display bar

    // [NEW - Task 5] Bookmarks & History controls to the right of the address bar.
    QPushButton* bookmarkToggleBtn_{nullptr}; // Star button ☆ / ★
    QPushButton* bookmarksBtn_{nullptr};      // Button to open the Bookmarks dialog
    QPushButton* historyBtn_{nullptr};        // Button to open the History dialog

    QProgressBar* progressBar_{nullptr}; // Thin 3px progress bar
    QWebEngineView* view_{nullptr};      // Chromium display view

    // [NEW - Task 5] Persistent JSON storage layer (QSaveFile) + QSettings (homeUrl).
    BrowserStorage storage_;

    QString homeUrl_;       // Loaded from storage_.homeUrl() on initialization
    bool isLoading_{false}; // Flag to distinguish Reload / Stop button state
};