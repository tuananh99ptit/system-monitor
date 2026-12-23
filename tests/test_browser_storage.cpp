#include "browser_storage.h"

#include <QCoreApplication>
#include <QDebug>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);

    // Tách riêng tên app để không ghi đè QSettings thật của monitor_gui
    app.setOrganizationName(QStringLiteral("SystemMonitorTest"));
    app.setApplicationName(QStringLiteral("StorageSmokeTest"));

    int failed = 0;
    auto check = [&failed](bool ok, const char* name) {
        if (ok) {
            qInfo() << "[PASS]" << name;
        } else {
            qWarning() << "[FAIL]" << name;
            ++failed;
        }
    };

    // Tạo thư mục tạm (tự xóa khi thoát hàm main)
    QTemporaryDir tempDir;
    check(tempDir.isValid(), "QTemporaryDir created");
    if (!tempDir.isValid()) {
        return 1;
    }

    BrowserStorage storage(tempDir.path());

    // 1. Test Bookmarks: thêm, chặn trùng (khác dấu '/'), kiểm tra, xóa
    check(storage.addBookmark(QStringLiteral("Example"), QStringLiteral("https://example.com")),
          "Add bookmark example.com");
    check(!storage.addBookmark(QStringLiteral("Dup"), QStringLiteral("https://example.com/")),
          "Reject duplicate bookmark with trailing slash");
    check(storage.isBookmarked(QStringLiteral("example.com")),
          "isBookmarked normalizes missing scheme");
    check(storage.removeBookmark(QStringLiteral("https://example.com")),
          "Remove existing bookmark");
    check(!storage.isBookmarked(QStringLiteral("example.com")),
          "Bookmark removed successfully");

    // 2. Test History: thêm, gộp trùng khi reload liên tiếp, cập nhật title muộn, bỏ about:blank
    check(storage.addHistoryEntry(QStringLiteral("Qt"), QStringLiteral("qt.io")),
          "Add history qt.io");
    check(storage.addHistoryEntry(QStringLiteral("Qt Reload"), QStringLiteral("https://qt.io/")),
          "Reload same URL updates entry");
    check(storage.loadHistory().size() == 1,
          "Consecutive reload does not duplicate row");
    check(storage.updateLatestHistoryTitle(QStringLiteral("https://qt.io/"), QStringLiteral("Qt Official")),
          "Update latest history title");
    check(!storage.addHistoryEntry(QStringLiteral("Blank"), QStringLiteral("about:blank")),
          "Ignore about:blank in history");

    const auto history = storage.loadHistory();
    check(history.size() == 1 && history.first().title == QStringLiteral("Qt Official"),
          "History keeps updated title");
    check(storage.clearHistory() && storage.loadHistory().isEmpty(),
          "Clear history writes empty list");

    // 3. Test Home URL qua QSettings
    storage.setHomeUrl(QStringLiteral("qt.io"));
    check(storage.homeUrl() == QStringLiteral("https://qt.io/"),
          "Home URL normalized and persisted via QSettings");

    // 4. Test phục hồi an toàn khi JSON bị hỏng
    QFile badFile(storage.bookmarksFilePath());
    if (badFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        badFile.write("{broken json");
        badFile.close();
    }
    check(storage.loadBookmarks().isEmpty(),
          "Corrupted JSON returns empty list without crashing");

    // Dọn file QSettings tạm vừa tạo cho bài test
    QString settingsPath;
    {
        QSettings settings;
        settingsPath = settings.fileName();
    }
    if (!settingsPath.isEmpty()) {
        QFile::remove(settingsPath);
    }

    qInfo() << "Summary -> failed:" << failed;
    return failed == 0 ? 0 : 1;
}