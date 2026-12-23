#include "browser_widget.h"

#include <QHBoxLayout>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QWebEngineHistory>
#include <QWebEngineView>

BrowserWidget::BrowserWidget(QWidget* parent)
    : QWidget(parent)
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 1. Horizontal navigation bar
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

    navLayout->addWidget(backBtn_);
    navLayout->addWidget(forwardBtn_);
    navLayout->addWidget(reloadBtn_);
    navLayout->addWidget(homeBtn_);
    navLayout->addWidget(addressBar_, 1);

    // 2. Thin progress bar (3px tall), only shown while a page is loading
    progressBar_ = new QProgressBar(this);
    progressBar_->setRange(0, 100);
    progressBar_->setTextVisible(false);
    progressBar_->setFixedHeight(3);
    progressBar_->setVisible(false);

    // 3. Qt WebEngine web view frame
    view_ = new QWebEngineView(this);

    mainLayout->addWidget(navBar);
    mainLayout->addWidget(progressBar_);
    mainLayout->addWidget(view_, 1);

    // Connect controls -> QWebEngineView
    connect(backBtn_, &QPushButton::clicked, view_, &QWebEngineView::back);
    connect(forwardBtn_, &QPushButton::clicked, view_, &QWebEngineView::forward);
    connect(reloadBtn_, &QPushButton::clicked, this, &BrowserWidget::onReloadOrStopClicked);
    connect(homeBtn_, &QPushButton::clicked, this, &BrowserWidget::onHomeClicked);
    connect(addressBar_, &QLineEdit::returnPressed, this, &BrowserWidget::onAddressEntered);

    // Connect QWebEngineView -> sync back up to the UI
    connect(view_, &QWebEngineView::urlChanged, this, &BrowserWidget::onUrlChanged);
    connect(view_, &QWebEngineView::titleChanged, this, &BrowserWidget::onTitleChanged);
    connect(view_, &QWebEngineView::loadStarted, this, &BrowserWidget::onLoadStarted);
    connect(view_, &QWebEngineView::loadProgress, this, &BrowserWidget::onLoadProgress);
    connect(view_, &QWebEngineView::loadFinished, this, &BrowserWidget::onLoadFinished);

    updateNavigationButtons();
    navigateTo(homeUrl_);
}

void BrowserWidget::navigateTo(const QString& rawUrl)
{
    const QUrl target = normalizeUrl(rawUrl);
    if (!target.isValid() || target.isEmpty() || !view_) {
        return;
    }

    addressBar_->setText(target.toString());
    addressBar_->setCursorPosition(0);
    view_->setUrl(target);
}

void BrowserWidget::setHomeUrl(const QString& url)
{
    const QUrl normalized = normalizeUrl(url);
    if (normalized.isValid() && !normalized.isEmpty()) {
        homeUrl_ = normalized.toString();
    }
}

QString BrowserWidget::homeUrl() const
{
    return homeUrl_;
}

void BrowserWidget::onAddressEntered()
{
    navigateTo(addressBar_->text());
    if (view_) {
        view_->setFocus();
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

void BrowserWidget::onUrlChanged(const QUrl& url)
{
    addressBar_->setText(url.toString());
    addressBar_->setCursorPosition(0);
    updateNavigationButtons();
}

void BrowserWidget::onTitleChanged(const QString& title)
{
    emit pageTitleChanged(title);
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

void BrowserWidget::onLoadFinished(bool /*ok*/)
{
    isLoading_ = false;
    reloadBtn_->setText(QStringLiteral("↻"));
    reloadBtn_->setToolTip(QStringLiteral("Reload"));
    progressBar_->setVisible(false);
    updateNavigationButtons();
}

QUrl BrowserWidget::normalizeUrl(const QString& rawInput) const
{
    const QString trimmed = rawInput.trimmed();
    if (trimmed.isEmpty()) {
        return QUrl();
    }

    if (trimmed.contains(QStringLiteral("://")) ||
        trimmed.startsWith(QStringLiteral("about:"), Qt::CaseInsensitive)) {
        return QUrl::fromUserInput(trimmed);
    }

    const bool isLocalHost =
        trimmed.compare(QStringLiteral("localhost"), Qt::CaseInsensitive) == 0 ||
        trimmed.startsWith(QStringLiteral("localhost:"), Qt::CaseInsensitive) ||
        trimmed.startsWith(QStringLiteral("localhost/"), Qt::CaseInsensitive) ||
        trimmed.compare(QStringLiteral("127.0.0.1"), Qt::CaseInsensitive) == 0 ||
        trimmed.startsWith(QStringLiteral("127.0.0.1:")) ||
        trimmed.startsWith(QStringLiteral("127.0.0.1/"));

    if (isLocalHost) {
        return QUrl::fromUserInput(QStringLiteral("http://") + trimmed);
    }

    return QUrl::fromUserInput(QStringLiteral("https://") + trimmed);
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