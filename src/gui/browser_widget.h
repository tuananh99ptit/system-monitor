#pragma once

// QWidget is the base class of every UI component in Qt Widgets.
#include <QWidget>

// Forward declaration of QWebEngineView instead of a direct #include in the .h file:
// helps reduce compile time for any file that only #include "browser_widget.h" (such as main_window.h).
class QWebEngineView;

// The BrowserWidget class wraps the entire embedded web browser into an independent widget,
// so later in Task 2 you only need addTab(browserWidget_, "Browser") into a QTabWidget to use it immediately.
class BrowserWidget : public QWidget
{
    // Mandatory macro so MOC (Meta-Object Compiler) supports Signal/Slot for the following tasks (Task 3 -> 5).
    Q_OBJECT

public:
    // explicit prevents implicit conversion from QWidget* to BrowserWidget.
    // parent = nullptr follows Qt's parent-child memory management convention (QObject automatically frees child widgets).
    explicit BrowserWidget(QWidget* parent = nullptr);

    // Mark override to ensure it correctly overrides QWidget's virtual destructor.
    // Use = default because the view_ pointer is managed by Qt through the parent-child tree (this), so no manual delete is needed.
    ~BrowserWidget() override = default;

private:
    // Pointer to the Qt WebEngine web-rendering engine (Chromium-based).
    // Initialized to nullptr to avoid a garbage pointer.
    QWebEngineView* view_{nullptr};
};