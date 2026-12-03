#include "top_toolbar.h"
#include <QHBoxLayout>          // Arranges the control buttons horizontally on the toolbar
#include <QPushButton>          // Standard Qt Widgets push button class
#include <QStringLiteral>       // Creates QString string literals lightweightly

// Calls the base class QWidget constructor and assigns the parent widget
TopToolbar::TopToolbar(QWidget* parent) {
        // Creates the Refresh button with TopToolbar as parent for automatic memory management
        refreshButton_ = new QPushButton(QStringLiteral("Refresh"), this);

        // Creates the Settings button next to it so the user can open the application configuration dialog (Task 10)
        settingsButton_ = new QPushButton(QStringLiteral("Settings"), this);

        // When the Refresh button is clicked -> forwards it as TopToolbar's refreshClicked() signal
        connect(refreshButton_, &QPushButton::clicked, this, &TopToolbar::refreshClicked);

        // When the Settings button is clicked -> forwards it as TopToolbar's settingsClicked() signal
        connect(settingsButton_, &QPushButton::clicked, this, &TopToolbar::settingsClicked);

        //  Creates a horizontal layout attached directly to TopToolbar
        auto* layout = new QHBoxLayout(this);

        // Sets the outer margins (left, top, right, bottom) for a tidy toolbar
        layout->setContentsMargins(8, 6, 8, 6);

        // Adds the Refresh and Settings buttons to the horizontal layout, then pushes them left with addStretch()
        layout->addWidget(refreshButton_);
        layout->addWidget(settingsButton_);
        layout->addStretch();

        // Applies the layout to TopToolbar
        setLayout(layout);
}