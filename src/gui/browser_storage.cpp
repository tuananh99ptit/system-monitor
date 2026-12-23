// Always include the corresponding header at the top of the .cpp file to verify early that the header is self-contained.
#include "browser_storage.h"

// Provides QDateTime to get the current UTC timestamp and format it in ISO-8601.
#include <QDateTime>

// Provides qWarning() to log error messages when reading corrupted JSON or writing files fails.
#include <QDebug>

// Provides QDir to join cross-platform paths (filePath) and create directories recursively (mkpath).
#include <QDir>

// Provides QFile to check file existence and read JSON content from disk.
#include <QFile>

// Provides QJsonArray representing the JSON array "[ ... ]" (holding the bookmark/history list).
#include <QJsonArray>

// Provides QJsonDocument to convert back and forth between UTF-8 byte strings and the JSON object tree.
#include <QJsonDocument>

// Provides QJsonObject representing a JSON object "{ key: value }".
#include <QJsonObject>

// Provides QJsonParseError to know the exact reason/position of an error if the JSON file has broken syntax.
#include <QJsonParseError>

// Provides QSaveFile to write files atomically: write a temp file then rename() on commit().
#include <QSaveFile>

// Provides QSettings to store a single config key-value pair (browser/homeUrl).
#include <QSettings>

// Provides QStandardPaths::AppDataLocation pointing to the standard per-user XDG data directory.
#include <QStandardPaths>

// Provides QUrl to parse and normalize the scheme, host, and path of a web address.
#include <QUrl>

// Anonymous namespace: utility functions inside are only visible within this .cpp file
// (similar to static free functions in C), helping avoid exposing the QJsonArray type to the .h header.
namespace {

// Create a current UTC timestamp string in ISO-8601 format (e.g. "2026-12-23T16:48:00Z").
// Store UTC so the data stays consistent even if the system changes time zones.
QString currentUtcTimestamp()
{
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
}

// Read a JSON file from disk and verify the JSON root is an array ([...]).
QJsonArray readJsonArray(const QString& filePath)
{
    // If the file doesn't exist yet (first run) -> treat it as a normal empty array, no error printed.
    if (!QFile::exists(filePath)) {
        return QJsonArray();
    }

    // Open the file in read-only mode.
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "[BrowserStorage] Failed to open file for reading:"
                   << filePath << "-" << file.errorString();
        return QJsonArray();
    }

    // Read all bytes of the file into memory then close early to return the file descriptor to the OS.
    const QByteArray rawBytes = file.readAll();
    file.close();

    // If the file is empty (only whitespace) -> safely return an empty array.
    if (rawBytes.trimmed().isEmpty()) {
        return QJsonArray();
    }

    // Parse the JSON syntax and capture error details via the parseError variable.
    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(rawBytes, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "[BrowserStorage] Invalid JSON syntax in"
                   << filePath << ":" << parseError.errorString();
        return QJsonArray();
    }

    // Defensive check for the case someone edited the file into an object "{}" instead of an array "[]".
    if (!document.isArray()) {
        qWarning() << "[BrowserStorage] Expected JSON array at root of" << filePath;
        return QJsonArray();
    }

    return document.array();
}

// Write a JSON array to disk atomically using QSaveFile.
bool writeJsonArray(const QString& filePath, const QJsonArray& array)
{
    // QSaveFile automatically creates a temp file in the same directory as filePath when open() is called.
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "[BrowserStorage] Failed to open temp file for writing:"
                   << filePath << "-" << file.errorString();
        return false;
    }

    // Convert QJsonArray -> indented UTF-8 JSON string so the user can easily read it with cat.
    const QByteArray jsonBytes = QJsonDocument(array).toJson(QJsonDocument::Indented);

    // Check that the number of bytes actually written matches the full array length
    // (guards against a disk-full error mid-write).
    const qint64 bytesWritten = file.write(jsonBytes);
    if (bytesWritten != jsonBytes.size()) {
        qWarning() << "[BrowserStorage] Short write while saving"
                   << filePath << "- wrote" << bytesWritten << "of" << jsonBytes.size() << "bytes";
        // Cancel the temp file so the old target file on disk is not corrupted.
        file.cancelWriting();
        return false;
    }

    // commit() flushes the data and atomically rename()s to replace the target file (DO NOT call file.close()).
    if (!file.commit()) {
        qWarning() << "[BrowserStorage] Failed to commit saved file:"
                   << filePath << "-" << file.errorString();
        return false;
    }

    return true;
}

// Helper converting the HistoryEntry list -> QJsonArray for reuse by both add/update History.
QJsonArray historyEntriesToJson(const QList<HistoryEntry>& entries)
{
    QJsonArray array;
    for (const HistoryEntry& entry : entries) {
        QJsonObject obj;
        obj.insert(QStringLiteral("title"), entry.title);
        obj.insert(QStringLiteral("url"), entry.url);
        obj.insert(QStringLiteral("visitedAt"), entry.visitedAt);
        array.append(obj);
    }
    return array;
}

// Helper converting the BookmarkEntry list -> QJsonArray for reuse by both add/remove Bookmark.
QJsonArray bookmarkEntriesToJson(const QList<BookmarkEntry>& entries)
{
    QJsonArray array;
    for (const BookmarkEntry& entry : entries) {
        QJsonObject obj;
        obj.insert(QStringLiteral("title"), entry.title);
        obj.insert(QStringLiteral("url"), entry.url);
        obj.insert(QStringLiteral("createdAt"), entry.createdAt);
        array.append(obj);
    }
    return array;
}

} // namespace

// Constructor: determine the storage directory, join the paths of the 2 JSON files, and ensure the directory exists.
BrowserStorage::BrowserStorage(const QString& storageDirOverride)
{
    const QString overrideTrimmed = storageDirOverride.trimmed();
    if (!overrideTrimmed.isEmpty()) {
        // When a test path is passed from outside -> use exactly that directory.
        storageDir_ = overrideTrimmed;
    } else {
        // When running normally -> use the standard per-user data directory on Linux (~/.local/share/...).
        storageDir_ = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    }

    // Use QDir::filePath() to join "/" correctly on every operating system.
    bookmarksPath_ = QDir(storageDir_).filePath(QStringLiteral("bookmarks.json"));
    historyPath_ = QDir(storageDir_).filePath(QStringLiteral("history.json"));

    // Pre-create the directory during construction.
    ensureStorageDirExists();
}

// Return the path of the directory currently holding bookmarks.json and history.json.
QString BrowserStorage::storageDir() const
{
    return storageDir_;
}

// Return the full path of bookmarks.json.
QString BrowserStorage::bookmarksFilePath() const
{
    return bookmarksPath_;
}

// Return the full path of history.json.
QString BrowserStorage::historyFilePath() const
{
    return historyPath_;
}

// Ensure the storageDir_ directory exists before every write.
bool BrowserStorage::ensureStorageDirExists() const
{
    if (storageDir_.isEmpty()) {
        qWarning() << "[BrowserStorage] Storage directory path is empty";
        return false;
    }

    // mkpath(".") on the QDir(storageDir_) object is equivalent to the command "mkdir -p <storageDir_>".
    QDir dir(storageDir_);
    if (dir.exists()) {
        return true;
    }

    if (!dir.mkpath(QStringLiteral("."))) {
        qWarning() << "[BrowserStorage] Failed to create storage directory:" << storageDir_;
        return false;
    }
    return true;
}

// Normalize the URL to a uniform form so Bookmark/History duplicate comparisons are accurate.
QString BrowserStorage::normalizeUrl(const QString& rawInput)
{
    const QString trimmed = rawInput.trimmed();
    if (trimmed.isEmpty()) {
        return QString();
    }

    QUrl parsed;
    // Keep as-is if the user/browser already provided a protocol (http://, https://, file://...) or "about:".
    if (trimmed.contains(QStringLiteral("://")) ||
        trimmed.startsWith(QStringLiteral("about:"), Qt::CaseInsensitive)) {
        parsed = QUrl::fromUserInput(trimmed);
    } else {
        // Localhost / 127.0.0.1 default to http:// (same logic as Task 3 in BrowserWidget).
        const bool isLocalHost =
            trimmed.compare(QStringLiteral("localhost"), Qt::CaseInsensitive) == 0 ||
            trimmed.startsWith(QStringLiteral("localhost:"), Qt::CaseInsensitive) ||
            trimmed.startsWith(QStringLiteral("localhost/"), Qt::CaseInsensitive) ||
            trimmed.compare(QStringLiteral("127.0.0.1"), Qt::CaseInsensitive) == 0 ||
            trimmed.startsWith(QStringLiteral("127.0.0.1:")) ||
            trimmed.startsWith(QStringLiteral("127.0.0.1/"));

        const QString prefix = isLocalHost ? QStringLiteral("http://") : QStringLiteral("https://");
        parsed = QUrl::fromUserInput(prefix + trimmed);
    }

    // Discard malformed URL strings.
    if (!parsed.isValid() || parsed.isEmpty()) {
        return QString();
    }

    // Unify the trailing "/" for http/https root URLs:
    // "https://example.com" and "https://example.com/" both normalize to "https://example.com/"
    // to avoid storing two different bookmarks for the same web page.
    const QString scheme = parsed.scheme().toLower();
    if ((scheme == QStringLiteral("http") || scheme == QStringLiteral("https")) &&
        parsed.path().isEmpty()) {
        parsed.setPath(QStringLiteral("/"));
    }

    return parsed.toString();
}

// ===================== GROUP 1: BOOKMARKS =====================

// Read and convert each element in bookmarks.json into QList<BookmarkEntry>.
QList<BookmarkEntry> BrowserStorage::loadBookmarks() const
{
    QList<BookmarkEntry> result;
    const QJsonArray array = readJsonArray(bookmarksPath_);

    // Pre-allocate capacity to avoid reallocating multiple times inside the loop.
    result.reserve(array.size());

    for (const QJsonValue& value : array) {
        // Safely skip if an element in the array is a wrong type (not a JSON object).
        if (!value.isObject()) {
            continue;
        }

        const QJsonObject obj = value.toObject();
        // Use value() instead of operator[] for a clean read without accidentally creating empty keys.
        const QString url = normalizeUrl(obj.value(QStringLiteral("url")).toString());
        if (url.isEmpty()) {
            continue; // Skip entries without a valid URL
        }

        BookmarkEntry entry;
        entry.url = url;
        // If the title is empty, use the URL itself as a fallback display label.
        const QString title = obj.value(QStringLiteral("title")).toString().trimmed();
        entry.title = title.isEmpty() ? url : title;
        entry.createdAt = obj.value(QStringLiteral("createdAt")).toString();
        result.append(entry);
    }

    return result;
}

// Add a new bookmark if the URL is valid and doesn't already exist in the list.
bool BrowserStorage::addBookmark(const QString& title, const QString& url)
{
    const QString normalizedUrl = normalizeUrl(url);
    if (normalizedUrl.isEmpty()) {
        return false;
    }

    if (!ensureStorageDirExists()) {
        return false;
    }

    // Read the existing list from disk.
    QList<BookmarkEntry> entries = loadBookmarks();

    // Duplicate URL check: if already present, don't add a duplicate.
    for (const BookmarkEntry& existing : entries) {
        if (existing.url == normalizedUrl) {
            return false;
        }
    }

    // Create a new record with the trimmed title (using the URL if the page has no title).
    const QString cleanTitle = title.trimmed();
    BookmarkEntry newEntry;
    newEntry.title = cleanTitle.isEmpty() ? normalizedUrl : cleanTitle;
    newEntry.url = normalizedUrl;
    newEntry.createdAt = currentUtcTimestamp();

    // Append to the end of the list and write atomically to bookmarks.json.
    entries.append(newEntry);
    return writeJsonArray(bookmarksPath_, bookmarkEntriesToJson(entries));
}

// Remove the bookmark matching the normalized URL from bookmarks.json.
bool BrowserStorage::removeBookmark(const QString& url)
{
    const QString normalizedUrl = normalizeUrl(url);
    if (normalizedUrl.isEmpty()) {
        return false;
    }

    QList<BookmarkEntry> entries = loadBookmarks();
    bool removed = false;

    // Iterate and remove the entry with the matching URL (break early since each URL is stored only once).
    for (int i = 0; i < entries.size(); ++i) {
        if (entries.at(i).url == normalizedUrl) {
            entries.removeAt(i);
            removed = true;
            break;
        }
    }

    // The URL to remove wasn't found -> no need to rewrite the disk file.
    if (!removed) {
        return false;
    }

    if (!ensureStorageDirExists()) {
        return false;
    }
    return writeJsonArray(bookmarksPath_, bookmarkEntriesToJson(entries));
}

// Check whether a URL is already in bookmarks.json.
bool BrowserStorage::isBookmarked(const QString& url) const
{
    const QString normalizedUrl = normalizeUrl(url);
    if (normalizedUrl.isEmpty()) {
        return false;
    }

    const QList<BookmarkEntry> entries = loadBookmarks();
    for (const BookmarkEntry& entry : entries) {
        if (entry.url == normalizedUrl) {
            return true;
        }
    }
    return false;
}

// ===================== GROUP 2: HISTORY =====================

// Read and convert history.json into QList<HistoryEntry> (the first element is the newest).
QList<HistoryEntry> BrowserStorage::loadHistory() const
{
    QList<HistoryEntry> result;
    const QJsonArray array = readJsonArray(historyPath_);
    result.reserve(array.size());

    for (const QJsonValue& value : array) {
        if (!value.isObject()) {
            continue;
        }

        const QJsonObject obj = value.toObject();
        const QString url = normalizeUrl(obj.value(QStringLiteral("url")).toString());
        if (url.isEmpty()) {
            continue;
        }

        HistoryEntry entry;
        entry.url = url;
        const QString title = obj.value(QStringLiteral("title")).toString().trimmed();
        entry.title = title.isEmpty() ? url : title;
        entry.visitedAt = obj.value(QStringLiteral("visitedAt")).toString();
        result.append(entry);
    }

    return result;
}

// Record a new visit at the top of history (with consecutive-duplicate prevention and a 300-entry cap).
bool BrowserStorage::addHistoryEntry(const QString& title, const QString& url)
{
    const QString normalizedUrl = normalizeUrl(url);
    // Ignore empty URLs or internal browser pages like "about:blank".
    if (normalizedUrl.isEmpty() ||
        normalizedUrl.startsWith(QStringLiteral("about:"), Qt::CaseInsensitive)) {
        return false;
    }

    if (!ensureStorageDirExists()) {
        return false;
    }

    QList<HistoryEntry> entries = loadHistory();
    const QString cleanTitle = title.trimmed();
    const QString now = currentUtcTimestamp();

    // Prevent consecutive duplicates when the user presses Reload on the same page:
    // only update the latest timestamp and title (if the new title is non-empty).
    if (!entries.isEmpty() && entries.first().url == normalizedUrl) {
        entries.first().visitedAt = now;
        if (!cleanTitle.isEmpty()) {
            entries.first().title = cleanTitle;
        }
        return writeJsonArray(historyPath_, historyEntriesToJson(entries));
    }

    // Create a new record and prepend it (index 0) so history is always newest -> oldest.
    HistoryEntry newEntry;
    newEntry.title = cleanTitle.isEmpty() ? normalizedUrl : cleanTitle;
    newEntry.url = normalizedUrl;
    newEntry.visitedAt = now;
    entries.prepend(newEntry);

    // If the list exceeds the limit (300 entries) -> trim the oldest records at the end of the array.
    while (entries.size() > kMaxHistoryEntries) {
        entries.removeLast();
    }

    return writeJsonArray(historyPath_, historyEntriesToJson(entries));
}

// Patch the real title back onto the newest history row when titleChanged fires late after loadFinished.
bool BrowserStorage::updateLatestHistoryTitle(const QString& url, const QString& title)
{
    const QString normalizedUrl = normalizeUrl(url);
    const QString cleanTitle = title.trimmed();
    if (normalizedUrl.isEmpty() || cleanTitle.isEmpty()) {
        return false;
    }

    QList<HistoryEntry> entries = loadHistory();
    // Only update if the first record matches the current URL and the title really differs.
    if (entries.isEmpty() ||
        entries.first().url != normalizedUrl ||
        entries.first().title == cleanTitle) {
        return false;
    }

    if (!ensureStorageDirExists()) {
        return false;
    }

    entries.first().title = cleanTitle;
    return writeJsonArray(historyPath_, historyEntriesToJson(entries));
}

// Clear all history by overwriting an empty JSON array "[]" into history.json.
bool BrowserStorage::clearHistory()
{
    if (!ensureStorageDirExists()) {
        return false;
    }
    return writeJsonArray(historyPath_, QJsonArray());
}

// ===================== GROUP 3: HOME URL (QSettings) =====================

// Read the browser/homeUrl key from QSettings (auto-fallback to kDefaultHomeUrl if not saved or an invalid URL).
QString BrowserStorage::homeUrl() const
{
    QSettings settings;
    const QString defaultUrl = QString::fromLatin1(kDefaultHomeUrl);
    const QString rawSaved = settings.value(QString::fromLatin1(kHomeUrlSettingsKey), defaultUrl).toString();
    const QString normalized = normalizeUrl(rawSaved);
    return normalized.isEmpty() ? defaultUrl : normalized;
}

// Normalize and save the new home page URL to QSettings.
void BrowserStorage::setHomeUrl(const QString& url)
{
    const QString normalized = normalizeUrl(url);
    if (normalized.isEmpty()) {
        return; // Don't overwrite the old value if the input string is empty or invalid
    }

    QSettings settings;
    settings.setValue(QString::fromLatin1(kHomeUrlSettingsKey), normalized);
}