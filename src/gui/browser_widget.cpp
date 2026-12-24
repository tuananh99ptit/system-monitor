#include "browser_widget.h"

#include <QAbstractItemView> // Provides enum QAbstractItemView::SingleSelection
#include <QDateTime>         // Convert UTC ISO-8601 timestamp to local time when displaying
#include <QDialog>           // Modal dialog for Bookmarks and History
#include <QHBoxLayout>
#include <QLabel>            // Label counting items in the dialog
#include <QLineEdit>         // Address bar and search box to filter history
#include <QListWidget>       // List of Bookmark / History items (matches existing Dark/Light QSS)
#include <QMessageBox>       // Confirmation dialog before clearing history
#include <QProgressBar>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QWebEngineHistory> // Required to call canGoBack() / canGoForward()
#include <QWebEngineView>

BrowserWidget::BrowserWidget(QWidget* parent)
    : QWidget(parent)
{
    // [NEW - Task 5] Read home page from QSettings (falls back to https://example.com/).
    homeUrl_ = storage_.homeUrl();

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 1. Horizontal navigation bar above the web view.
    auto* navBar = new QWidget(this);
    auto* navLayout = new QHBoxLayout(navBar);
    navLayout->setContentsMargins(6, 6, 6, 6);
    navLayout->setSpacing(4);

    backBtn_ = new QPushButton(QStringLiteral("←"), navBar);
    backBtn_->setToolTip(QStringLiteral("Back"));
    backBtn_->setFixedWidth(34);

    forwardBtn_ = new QPushButton(QStringLiteral("→"), navBar);
    forwardBtn_->setToolTip(QStringLiteral("Forward"));
    forwardBtn_->setFixedWidth(34);

    reloadBtn_ = new QPushButton(QStringLiteral("↻"), navBar);
    reloadBtn_->setToolTip(QStringLiteral("Reload"));
    reloadBtn_->setFixedWidth(34);

    homeBtn_ = new QPushButton(QStringLiteral("Home"), navBar);
    homeBtn_->setToolTip(QStringLiteral("Go to home page"));

    addressBar_ = new QLineEdit(navBar);
    addressBar_->setPlaceholderText(QStringLiteral("Enter URL (e.g. qt.io, https://example.com)"));
    addressBar_->setClearButtonEnabled(true);

    // [NEW - Task 5] Three Bookmarks & History buttons on the right side of the address bar.
    bookmarkToggleBtn_ = new QPushButton(QStringLiteral("☆"), navBar);
    bookmarkToggleBtn_->setToolTip(QStringLiteral("Bookmark this page"));
    bookmarkToggleBtn_->setFixedWidth(34);

    bookmarksBtn_ = new QPushButton(QStringLiteral("Bookmarks"), navBar);
    bookmarksBtn_->setToolTip(QStringLiteral("Manage saved bookmarks"));

    historyBtn_ = new QPushButton(QStringLiteral("History"), navBar);
    historyBtn_->setToolTip(QStringLiteral("View and clear browsing history"));

    navLayout->addWidget(backBtn_);
    navLayout->addWidget(forwardBtn_);
    navLayout->addWidget(reloadBtn_);
    navLayout->addWidget(homeBtn_);
    navLayout->addWidget(addressBar_, 1); // stretch = 1 so the URL field takes all remaining width
    navLayout->addWidget(bookmarkToggleBtn_);
    navLayout->addWidget(bookmarksBtn_);
    navLayout->addWidget(historyBtn_);

    // 2. Thin 3px progress bar right below the navigation bar.
    progressBar_ = new QProgressBar(this);
    progressBar_->setRange(0, 100);
    progressBar_->setTextVisible(false);
    progressBar_->setFixedHeight(3);
    progressBar_->setVisible(false);

    // 3. Qt WebEngine web view.
    view_ = new QWebEngineView(this);

    mainLayout->addWidget(navBar);
    mainLayout->addWidget(progressBar_);
    mainLayout->addWidget(view_, 1);

    // Connect controls for Task 3.
    connect(backBtn_, &QPushButton::clicked, view_, &QWebEngineView::back);
    connect(forwardBtn_, &QPushButton::clicked, view_, &QWebEngineView::forward);
    connect(reloadBtn_, &QPushButton::clicked, this, &BrowserWidget::onReloadOrStopClicked);
    connect(homeBtn_, &QPushButton::clicked, this, &BrowserWidget::onHomeClicked);
    connect(addressBar_, &QLineEdit::returnPressed, this, &BrowserWidget::onAddressEntered);

    // [NEW - Task 5] Connect the 3 Bookmarks and History buttons.
    connect(bookmarkToggleBtn_, &QPushButton::clicked, this, &BrowserWidget::onToggleBookmarkClicked);
    connect(bookmarksBtn_, &QPushButton::clicked, this, &BrowserWidget::onShowBookmarksClicked);
    connect(historyBtn_, &QPushButton::clicked, this, &BrowserWidget::onShowHistoryClicked);

    // Connect the return flow from QWebEngineView up to the UI and storage layer.
    connect(view_, &QWebEngineView::urlChanged, this, &BrowserWidget::onUrlChanged);
    connect(view_, &QWebEngineView::titleChanged, this, &BrowserWidget::onTitleChanged);
    connect(view_, &QWebEngineView::loadStarted, this, &BrowserWidget::onLoadStarted);
    connect(view_, &QWebEngineView::loadProgress, this, &BrowserWidget::onLoadProgress);
    connect(view_, &QWebEngineView::loadFinished, this, &BrowserWidget::onLoadFinished);

    // Initialize button state and open the home page read from QSettings.
    updateNavigationButtons();
    navigateTo(homeUrl_);
    updateBookmarkButton();
}

void BrowserWidget::navigateTo(const QString& rawUrl)
{
    const QUrl target = normalizeUrl(rawUrl);
    if (!target.isValid() || target.isEmpty() || !view_) {
        return;
    }

    addressBar_->setText(target.toString());
    addressBar_->setCursorPosition(0); // Prefer showing the domain at the start of the URL bar
    view_->setUrl(target);
}

void BrowserWidget::setHomeUrl(const QString& url)
{
    // Use the same normalization as BrowserStorage and write to QSettings.
    const QString normalized = BrowserStorage::normalizeUrl(url);
    if (normalized.isEmpty()) {
        return;
    }

    homeUrl_ = normalized;
    storage_.setHomeUrl(normalized);
}

QString BrowserWidget::homeUrl() const
{
    return homeUrl_;
}

void BrowserWidget::onAddressEntered()
{
    navigateTo(addressBar_->text());
    if (view_) {
        view_->setFocus(); // Return focus to the web view so keyboard scrolling works immediately
    }
}

void BrowserWidget::onReloadOrStopClicked()
{
    if (!view_) {
        return;
    }

    if (isLoading_) {
        view_->stop();
    } else {
        view_->reload();
    }
}

void BrowserWidget::onHomeClicked()
{
    navigateTo(homeUrl_);
}

// [NEW - Task 5] Click ☆ / ★ to add or remove a bookmark for the current page.
void BrowserWidget::onToggleBookmarkClicked()
{
    const QString url = currentDisplayUrl();
    if (url.isEmpty() || url.startsWith(QStringLiteral("about:"), Qt::CaseInsensitive)) {
        return;
    }

    if (storage_.isBookmarked(url)) {
        storage_.removeBookmark(url);
    } else {
        storage_.addBookmark(currentDisplayTitle(), url);
    }

    updateBookmarkButton();
}

// [NEW - Task 5] Dialog to view, reopen, and delete bookmarks from bookmarks.json.
void BrowserWidget::onShowBookmarksClicked()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Bookmarks"));
    dialog.resize(620, 400);

    auto* layout = new QVBoxLayout(&dialog);

    auto* list = new QListWidget(&dialog);
    list->setSelectionMode(QAbstractItemView::SingleSelection);

    auto* statusLabel = new QLabel(&dialog);

    auto* btnRow = new QHBoxLayout();
    auto* openBtn = new QPushButton(QStringLiteral("Open"), &dialog);
    auto* removeBtn = new QPushButton(QStringLiteral("Remove"), &dialog);
    auto* closeBtn = new QPushButton(QStringLiteral("Close"), &dialog);
    openBtn->setDefault(true);

    btnRow->addWidget(openBtn);
    btnRow->addWidget(removeBtn);
    btnRow->addStretch(1);
    btnRow->addWidget(closeBtn);

    layout->addWidget(list, 1);
    layout->addWidget(statusLabel);
    layout->addLayout(btnRow);

    auto updateButtons = [&]() {
        const bool hasSelection = !list->selectedItems().isEmpty();
        openBtn->setEnabled(hasSelection);
        removeBtn->setEnabled(hasSelection);
    };

    auto populateList = [&]() {
        list->clear();
        const QList<BookmarkEntry> entries = storage_.loadBookmarks();
        for (const BookmarkEntry& entry : entries) {
            auto* item = new QListWidgetItem(
                QStringLiteral("%1\n%2").arg(entry.title, entry.url),
                list
            );
            // Store the normalized URL in Qt::UserRole to retrieve directly when opening or deleting.
            item->setData(Qt::UserRole, entry.url);
            if (!entry.createdAt.isEmpty()) {
                const QDateTime dt = QDateTime::fromString(entry.createdAt, Qt::ISODate).toLocalTime();
                if (dt.isValid()) {
                    item->setToolTip(
                        QStringLiteral("Saved: %1").arg(dt.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")))
                    );
                }
            }
        }

        statusLabel->setText(entries.isEmpty()
            ? QStringLiteral("No bookmarks saved yet. Click ☆ on the toolbar to save a page.")
            : QStringLiteral("%1 bookmark(s) saved.").arg(entries.size()));
        updateButtons();
    };

    auto openItem = [&](QListWidgetItem* item) {
        if (!item) {
            return;
        }
        const QString url = item->data(Qt::UserRole).toString();
        if (!url.isEmpty()) {
            navigateTo(url);
            dialog.accept();
        }
    };

    connect(list, &QListWidget::itemSelectionChanged, &dialog, updateButtons);
    connect(list, &QListWidget::itemDoubleClicked, &dialog, openItem);
    connect(openBtn, &QPushButton::clicked, &dialog, [&]() {
        const QList<QListWidgetItem*> selected = list->selectedItems();
        if (!selected.isEmpty()) {
            openItem(selected.first());
        }
    });
    connect(removeBtn, &QPushButton::clicked, &dialog, [&]() {
        const QList<QListWidgetItem*> selected = list->selectedItems();
        if (selected.isEmpty()) {
            return;
        }
        const QString url = selected.first()->data(Qt::UserRole).toString();
        if (storage_.removeBookmark(url)) {
            populateList();
            // Re-sync the star icon if the currently open page was just removed.
            updateBookmarkButton();
        }
    });
    connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::reject);

    populateList();
    dialog.exec();
}

// [NEW - Task 5] Dialog to view, filter by keyword, reopen, and clear all history from history.json.
void BrowserWidget::onShowHistoryClicked()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("History"));
    dialog.resize(680, 460);

    auto* layout = new QVBoxLayout(&dialog);

    auto* filterEdit = new QLineEdit(&dialog);
    filterEdit->setPlaceholderText(QStringLiteral("Filter by title or URL..."));
    filterEdit->setClearButtonEnabled(true);

    auto* list = new QListWidget(&dialog);
    list->setSelectionMode(QAbstractItemView::SingleSelection);

    auto* statusLabel = new QLabel(&dialog);

    auto* btnRow = new QHBoxLayout();
    auto* openBtn = new QPushButton(QStringLiteral("Open"), &dialog);
    auto* clearBtn = new QPushButton(QStringLiteral("Clear History"), &dialog);
    auto* closeBtn = new QPushButton(QStringLiteral("Close"), &dialog);
    openBtn->setDefault(true);

    btnRow->addWidget(openBtn);
    btnRow->addWidget(clearBtn);
    btnRow->addStretch(1);
    btnRow->addWidget(closeBtn);

    layout->addWidget(filterEdit);
    layout->addWidget(list, 1);
    layout->addWidget(statusLabel);
    layout->addLayout(btnRow);

    // Snapshot the list into RAM while the dialog is open so typing a filter doesn't re-read the JSON file repeatedly.
    QList<HistoryEntry> allEntries = storage_.loadHistory();

    auto updateButtons = [&]() {
        openBtn->setEnabled(!list->selectedItems().isEmpty());
        clearBtn->setEnabled(!allEntries.isEmpty());
    };

    auto populateList = [&]() {
        list->clear();
        const QString query = filterEdit->text().trimmed();
        int shownCount = 0;

        for (const HistoryEntry& entry : allEntries) {
            if (!query.isEmpty() &&
                !entry.title.contains(query, Qt::CaseInsensitive) &&
                !entry.url.contains(query, Qt::CaseInsensitive)) {
                continue;
            }

            QString localTimeText;
            if (!entry.visitedAt.isEmpty()) {
                const QDateTime dt = QDateTime::fromString(entry.visitedAt, Qt::ISODate).toLocalTime();
                if (dt.isValid()) {
                    localTimeText = dt.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
                }
            }

            const QString secondLine = localTimeText.isEmpty()
                ? entry.url
                : QStringLiteral("%1  (%2)").arg(entry.url, localTimeText);

            auto* item = new QListWidgetItem(
                QStringLiteral("%1\n%2").arg(entry.title, secondLine),
                list
            );
            item->setData(Qt::UserRole, entry.url);
            ++shownCount;
        }

        if (allEntries.isEmpty()) {
            statusLabel->setText(QStringLiteral("History is empty."));
        } else if (shownCount == allEntries.size()) {
            statusLabel->setText(QStringLiteral("%1 history entry(ies).").arg(allEntries.size()));
        } else {
            statusLabel->setText(
                QStringLiteral("Showing %1 of %2 entry(ies).").arg(shownCount).arg(allEntries.size())
            );
        }
        updateButtons();
    };

    auto openItem = [&](QListWidgetItem* item) {
        if (!item) {
            return;
        }
        const QString url = item->data(Qt::UserRole).toString();
        if (!url.isEmpty()) {
            navigateTo(url);
            dialog.accept();
        }
    };

    connect(filterEdit, &QLineEdit::textChanged, &dialog, populateList);
    connect(list, &QListWidget::itemSelectionChanged, &dialog, updateButtons);
    connect(list, &QListWidget::itemDoubleClicked, &dialog, openItem);
    connect(openBtn, &QPushButton::clicked, &dialog, [&]() {
        const QList<QListWidgetItem*> selected = list->selectedItems();
        if (!selected.isEmpty()) {
            openItem(selected.first());
        }
    });
    connect(clearBtn, &QPushButton::clicked, &dialog, [&]() {
        const auto answer = QMessageBox::question(
            &dialog,
            QStringLiteral("Clear History"),
            QStringLiteral("Delete all browsing history entries?"),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );
        if (answer != QMessageBox::Yes) {
            return;
        }
        if (storage_.clearHistory()) {
            allEntries.clear();
            populateList();
        }
    });
    connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::reject);

    populateList();
    dialog.exec();
}

void BrowserWidget::onUrlChanged(const QUrl& url)
{
    addressBar_->setText(url.toString());
    addressBar_->setCursorPosition(0);
    updateNavigationButtons();
    updateBookmarkButton(); // [NEW - Task 5] Update star icon when navigating to a different URL
}

void BrowserWidget::onTitleChanged(const QString& title)
{
    emit pageTitleChanged(title);

    // [NEW - Task 5] Patch the real title if titleChanged fires later than loadFinished(true).
    if (view_) {
        storage_.updateLatestHistoryTitle(view_->url().toString(), title);
    }
}

void BrowserWidget::onLoadStarted()
{
    isLoading_ = true;
    reloadBtn_->setText(QStringLiteral("✕"));
    reloadBtn_->setToolTip(QStringLiteral("Stop"));
    progressBar_->setValue(0);
    progressBar_->setVisible(true);
}

void BrowserWidget::onLoadProgress(int progress)
{
    progressBar_->setValue(progress);
}

void BrowserWidget::onLoadFinished(bool ok)
{
    isLoading_ = false;
    reloadBtn_->setText(QStringLiteral("↻"));
    reloadBtn_->setToolTip(QStringLiteral("Reload"));
    progressBar_->setVisible(false);
    updateNavigationButtons();
    updateBookmarkButton();

    // [NEW - Task 5] Only record history when the page loads successfully (automatically skips about:blank and merges duplicates on reload).
    if (ok) {
        storage_.addHistoryEntry(currentDisplayTitle(), currentDisplayUrl());
    }
}

QUrl BrowserWidget::normalizeUrl(const QString& rawInput) const
{
    const QString normalized = BrowserStorage::normalizeUrl(rawInput);
    if (normalized.isEmpty()) {
        return QUrl();
    }
    return QUrl(normalized);
}

void BrowserWidget::updateNavigationButtons()
{
    if (!view_ || !view_->history()) {
        backBtn_->setEnabled(false);
        forwardBtn_->setEnabled(false);
        return;
    }

    backBtn_->setEnabled(view_->history()->canGoBack());
    forwardBtn_->setEnabled(view_->history()->canGoForward());
}

void BrowserWidget::updateBookmarkButton()
{
    if (!bookmarkToggleBtn_) {
        return;
    }

    const QString url = currentDisplayUrl();
    const bool canBookmark = !url.isEmpty() && !url.startsWith(QStringLiteral("about:"), Qt::CaseInsensitive);
    bookmarkToggleBtn_->setEnabled(canBookmark);

    const bool saved = canBookmark && storage_.isBookmarked(url);
    bookmarkToggleBtn_->setText(saved ? QStringLiteral("★") : QStringLiteral("☆"));
    bookmarkToggleBtn_->setToolTip(saved ? QStringLiteral("Remove bookmark") : QStringLiteral("Bookmark this page"));
}

QString BrowserWidget::currentDisplayUrl() const
{
    if (view_ && !view_->url().isEmpty()) {
        return BrowserStorage::normalizeUrl(view_->url().toString());
    }
    if (addressBar_) {
        return BrowserStorage::normalizeUrl(addressBar_->text());
    }
    return QString();
}

QString BrowserWidget::currentDisplayTitle() const
{
    if (view_) {
        const QString title = view_->title().trimmed();
        if (!title.isEmpty()) {
            return title;
        }
    }
    return currentDisplayUrl();
}