#include "browser_widget.h"

// Provides the QUrl type used to pass a standard web address to QWebEngineView.
#include <QUrl>

// Provides a vertical layout so the web view automatically stretches to fill the entire BrowserWidget area.
#include <QVBoxLayout>

// Include the full definition of QWebEngineView in the .cpp file (where it is actually allocated and called).
#include <QWebEngineView>

BrowserWidget::BrowserWidget(QWidget* parent)
    : QWidget(parent)
{
    // Create a vertical layout attached directly to "this" (BrowserWidget owns this layout).
    auto* layout = new QVBoxLayout(this);

    // Set margins = 0 and spacing = 0 so the web page displays flush against the tab border, with no white frame gap.
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Allocate QWebEngineView with parent = this so Qt automatically frees the memory when the app closes.
    // Task 1 only uses this minimal frame to verify that Qt WebEngine builds and links successfully.
    view_ = new QWebEngineView(this);

    // Open a lightweight HTTPS page by default so that in Task 2, as soon as it is attached to a tab, rendering can be verified immediately.
    // Use QStringLiteral to create a compile-time string constant.
    view_->setUrl(QUrl(QStringLiteral("https://example.com")));

    // Add the web view to the layout and apply the layout to BrowserWidget.
    layout->addWidget(view_);
    setLayout(layout);
}