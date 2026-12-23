// Ensures this header is loaded by the compiler exactly once per translation unit (.cpp),
// avoiding duplicate declaration errors for struct BookmarkEntry / HistoryEntry / class BrowserStorage.
#pragma once

// Include QList (in Qt6, QList is the standard dynamic array container replacing the old QVector).
#include <QList>

// Include QString because the structs and functions all take/return Unicode strings directly by value/reference.
#include <QString>

// Data structure representing one Bookmark entry stored in bookmarks.json.
struct BookmarkEntry {
    QString title;     // Display title of the web page (e.g. "Example Domain")
    QString url;       // Normalized URL address (e.g. "https://example.com/")
    QString createdAt; // Save timestamp in ISO-8601 UTC format (e.g. "2026-12-23T16:48:00Z")
};

// Data structure representing one browsing History entry stored in history.json.
struct HistoryEntry {
    QString title;     // Web page title at the time of access
    QString url;       // Normalized URL address
    QString visitedAt; // Last visit timestamp in ISO-8601 UTC format
};

// Storage management class for the Browser tab:
//   - Bookmarks & History (arrays of objects) -> JSON file written atomically with QSaveFile.
//   - Home URL (a single config string) -> QSettings (shares the app's config system).
// Does not inherit QObject because the class needs no signal/slot -> lightweight, easy to test independently.
class BrowserStorage {
public:
    // Maximum number of history entries kept to prevent history.json from growing unboundedly.
    // static constexpr: a constant known at compile time, shared by all BrowserStorage objects.
    static constexpr int kMaxHistoryEntries = 300;

    // Default home page if QSettings has never stored the browser/homeUrl key.
    static constexpr const char* kDefaultHomeUrl = "https://example.com/";

    // Key name storing the Home URL inside QSettings (group "browser", key "homeUrl").
    static constexpr const char* kHomeUrlSettingsKey = "browser/homeUrl";

    // explicit prevents implicit conversion from QString to BrowserStorage.
    // storageDirOverride: empty by default -> automatically uses QStandardPaths::AppDataLocation.
    // When running unit tests or isolated smoke tests, pass a temporary directory (e.g. "/tmp/test_dir")
    // to avoid polluting real data in ~/.local/share/.
    explicit BrowserStorage(const QString& storageDirOverride = QString());

    // Getter functions returning path information (useful for debug logging or file inspection).
    // Marked const at the end of the function to commit that it does not change BrowserStorage's state.
    QString storageDir() const;
    QString bookmarksFilePath() const;
    QString historyFilePath() const;

    // ===================== GROUP 1: BOOKMARKS (bookmarks.json) =====================

    // Read the entire bookmark list from disk; returns an empty list if the file doesn't exist or the JSON is invalid.
    QList<BookmarkEntry> loadBookmarks() const;

    // Append a new bookmark to the end of the list and write atomically to bookmarks.json.
    // Returns false if the URL is empty/invalid, the URL already exists (duplicate prevention), or the file write fails.
    bool addBookmark(const QString& title, const QString& url);

    // Remove the bookmark matching the URL from bookmarks.json (returns true if removed and written successfully).
    bool removeBookmark(const QString& url);

    // Check whether a URL has already been bookmarked (after URL normalization).
    bool isBookmarked(const QString& url) const;

    // ===================== GROUP 2: HISTORY (history.json) =====================

    // Read the entire browsing history (element [0] is always the most recently visited page).
    QList<HistoryEntry> loadHistory() const;

    // Add a new visit to the top of history (ignores empty URLs and internal about: pages).
    // If the URL duplicates the newest record (user pressed Reload), only update visitedAt/title.
    // If it exceeds kMaxHistoryEntries (300 entries), automatically trim the oldest entries at the end of the array.
    bool addHistoryEntry(const QString& title, const QString& url);

    // Update the title of the newest record if it has the same URL (handles the case where
    // QWebEngineView emits titleChanged late after loadFinished has already written the history).
    bool updateLatestHistoryTitle(const QString& url, const QString& title);

    // Clear all browsing history by writing an empty JSON array "[]" to history.json.
    bool clearHistory();

    // ===================== GROUP 3: HOME URL (QSettings) =====================

    // Read the home page URL from QSettings; if missing or malformed, return kDefaultHomeUrl.
    QString homeUrl() const;

    // Normalize and save the new home page URL to QSettings (ignored if the URL is invalid).
    void setHomeUrl(const QString& url);

    // URL normalization exposed as a static function so it can be reused anywhere (e.g. Task 5 BrowserWidget)
    // without needing to create a new BrowserStorage object.
    static QString normalizeUrl(const QString& rawInput);

private:
    // Check and automatically create the storage directory if it doesn't exist (equivalent to mkdir -p).
    bool ensureStorageDirExists() const;

    QString storageDir_;    // Path to the directory containing the JSON files (e.g. ~/.local/share/...)
    QString bookmarksPath_; // Full path to bookmarks.json
    QString historyPath_;   // Full path to history.json
};