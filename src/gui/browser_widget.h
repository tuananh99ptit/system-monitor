// Ensures this header file is loaded by the compiler exactly once per translation unit (.cpp),
// avoiding the BrowserWidget class redefinition error (multiple definition / redefinition).
#pragma once

// [NEW - Task 3] Include the full QString Unicode string type because the class has a member variable homeUrl_ (QString)
// and functions/signals that take or return QString (must be included directly in the .h so the compiler knows the memory size).
#include <QString>

// [NEW - Task 3] Include the full QUrl type because the internal normalizeUrl() function returns a QUrl value
// and the onUrlChanged() slot takes a const QUrl& parameter.
#include <QUrl>

// QWidget is the base class of every UI component in Qt Widgets (windows, buttons, web views...).
#include <QWidget>

// [NEW - Task 3] Forward declarations of the navigation bar widget classes.
// Because in the .h file we only keep POINTERS (fixed 8-byte size on 64-bit) instead of creating objects directly,
// forward declarations help speed up compilation for any other file that only #include "browser_widget.h" (such as main_window.h).
class QLineEdit;      // URL input field (Address Bar)
class QProgressBar;   // Thin page-load progress bar placed under the navigation bar
class QPushButton;    // Navigation buttons: Back, Forward, Reload/Stop, Home

// Forward declaration of QWebEngineView instead of a direct #include in the .h file to reduce compile time.
class QWebEngineView;

// The BrowserWidget class wraps the entire embedded web browser into an independent widget,
// so MainWindow only needs addTab(browserWidget_, "Browser") into a QTabWidget to use it immediately.
class BrowserWidget : public QWidget
{
    // Mandatory macro so Qt's MOC (Meta-Object Compiler) generates code supporting the
    // Signal/Slot mechanism (connecting the navigation bar to QWebEngineView and sending the page title up to MainWindow).
    Q_OBJECT

public:
    // explicit: prevents the compiler from implicitly converting any QWidget* to BrowserWidget.
    // parent = nullptr: follows Qt's parent-child memory management convention (when the parent is destroyed, the child is freed automatically).
    explicit BrowserWidget(QWidget* parent = nullptr);

    // override: forces the compiler to check that we are correctly overriding QWidget's virtual destructor.
    // = default: uses the default destructor because all child widgets (view_, buttons, address bar...) have parent = this,
    // Qt will delete them automatically so no manual delete is needed (avoiding memory leak / double free bugs).
    ~BrowserWidget() override = default;

    // [NEW - Task 3] Public function to navigate to an arbitrary URL string (used when the app opens, when Home is pressed,
    // or reused in Task 5 when the user clicks a Bookmark / History entry).
    // Pass "const QString&" to avoid copying the string and to ensure the function does not modify the original data outside.
    void navigateTo(const QString& rawUrl);

    // [NEW - Task 3] Public function to update the new home page address (Task 5 will call this when changed in SettingsDialog).
    void setHomeUrl(const QString& url);

    // [NEW - Task 3] Returns the current home page URL.
    // The trailing "const" keyword commits that this function only reads data and does not change BrowserWidget's state.
    QString homeUrl() const;

signals:
    // [NEW - Task 3] Section declaring signals emitted by BrowserWidget itself (NO function body in the .cpp,
    // MOC auto-generates the implementation).
    // Emits the web page title up to MainWindow so the "Browser" tab label can be updated to match the current page.
    void pageTitleChanged(const QString& title);

private slots:
    // [NEW - Task 3] Internal event handler functions (placed under private so external classes can't call them directly):

    // Runs when the user presses Enter in the address bar (addressBar_::returnPressed) -> normalize and open the URL.
    void onAddressEntered();

    // Runs when reloadBtn_ is clicked: if loading (isLoading_ == true) then stop loading (stop),
    // if the load is finished then reload the page (reload).
    void onReloadOrStopClicked();

    // Runs when the Home button is clicked -> calls navigateTo(homeUrl_) to return to the home page.
    void onHomeClicked();

    // Runs when QWebEngineView emits urlChanged (e.g. the user clicks a link or the page redirects)
    // -> updates the text in the address bar and enables/disables the Back/Forward buttons.
    void onUrlChanged(const QUrl& url);

    // Runs when QWebEngineView emits titleChanged -> forwards the pageTitleChanged(title) signal up to MainWindow.
    void onTitleChanged(const QString& title);

    // Runs when a page starts loading -> sets isLoading_ = true, changes the "↻" button to "✕" and shows progressBar_.
    void onLoadStarted();

    // Runs continuously while a page is loading (progress from 0 to 100) -> updates the progressBar_.
    void onLoadProgress(int progress);

    // Runs when a page finishes loading (or is stopped/errors; ok = true if the load succeeded)
    // -> sets isLoading_ = false, changes "✕" back to "↻", hides progressBar_ and updates Back/Forward.
    void onLoadFinished(bool ok);

private:
    // [NEW - Task 3] Utility function that normalizes the user-entered string into a valid QUrl:
    // automatically prepends "http://" for localhost/127.0.0.1 and "https://" for shorthand domains (like "qt.io").
    // Marked const because the function only processes the input string and doesn't modify any member variable of the class.
    QUrl normalizeUrl(const QString& rawInput) const;

    // [NEW - Task 3] Internal function that checks web browsing history (canGoBack/canGoForward)
    // to automatically enable or disable the backBtn_ and forwardBtn_ buttons.
    void updateNavigationButtons();

    // [NEW - Task 3] Group of pointers to the UI components on the navigation bar.
    // All initialized to {nullptr} to avoid garbage pointers before being allocated with "new" in the constructor.
    QPushButton* backBtn_{nullptr};      // Back button (←)
    QPushButton* forwardBtn_{nullptr};   // Forward button (→)
    QPushButton* reloadBtn_{nullptr};    // Reload (↻) or Stop (✕) button
    QPushButton* homeBtn_{nullptr};      // Home button
    QLineEdit* addressBar_{nullptr};     // Current URL input and display bar
    QProgressBar* progressBar_{nullptr}; // Thin progress bar (3px) under the navigation bar

    // Pointer to the Qt WebEngine web-rendering engine (Chromium-based).
    // Initialized to {nullptr} to avoid a garbage pointer.
    QWebEngineView* view_{nullptr};

    // [NEW - Task 3] Stores the default home page address (QStringLiteral creates a compile-time string constant,
    // avoiding allocation overhead at runtime). Task 4 will load/save this value via QSettings.
    QString homeUrl_{QStringLiteral("https://example.com")};

    // [NEW - Task 3] Flag tracking whether a web page is currently loading,
    // helping the reloadBtn_ know whether to call view_->stop() or view_->reload() when clicked.
    bool isLoading_{false};
};