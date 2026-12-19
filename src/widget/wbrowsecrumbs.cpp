#include "widget/wbrowsecrumbs.h"

#include <QFontMetrics>
#include <algorithm>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QShowEvent>

#include "library/browsenav/browsenavigator.h"
#include "moc_wbrowsecrumbs.cpp"
#include "widget/wonscreenkeyboard.h"
#include "widget/wsearchlineedit.h"

WBrowseCrumbs::WBrowseCrumbs(QWidget* pParent, BrowseNavigator* pNavigator)
        : QWidget(pParent),
          WBaseWidget(this),
          m_pNavigator(pNavigator),
          m_pBack(new QPushButton(tr("BACK"), this)),
          m_pTrail(new QWidget(this)),
          m_pTrailLayout(new QHBoxLayout()) {
    setObjectName(QStringLiteral("BrowseCrumbs"));
    auto* pLayout = new QHBoxLayout(this);
    pLayout->setContentsMargins(0, 0, 0, 0);
    pLayout->setSpacing(0);

    m_pBack->setObjectName(QStringLiteral("BrowseCrumbBack"));
    m_pBack->setFocusPolicy(Qt::NoFocus);
    m_pBack->setFixedWidth(104);
    // as tall as the strip (and the CLASSIC button next to it): a push button only grows to fit its text by default
    m_pBack->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    connect(m_pBack, &QPushButton::clicked, this, [this]() {
        WOnScreenKeyboard::hideKeyboard(); // going back closes the keyboard too
        m_pNavigator->goBack();
        WSearchLineEdit::dropFocusOfCurrent();
    });
    pLayout->addWidget(m_pBack);

    m_pTrailLayout->setContentsMargins(14, 0, 0, 0);
    m_pTrailLayout->setSpacing(0);
    m_pTrail->setLayout(m_pTrailLayout);
    pLayout->addWidget(m_pTrail, 1);

    // Flat, square, finger-sized, in the skin's colours (the skin's QSS can restyle these by their object names)
    setStyleSheet(QStringLiteral(
            "#BrowseCrumbBack { background-color: #262626; color: #e5e6ea; border: 1px solid #3a3a3a; border-radius: 0;"
            "  font-size: 17px; font-weight: 600; padding: 0 8px; }"
            "#BrowseCrumbBack:pressed { background-color: #3478f2; color: #ffffff; }"
            "#BrowseCrumbBack:disabled { color: #55555a; }"
            "#BrowseCrumb { background: transparent; color: #8c8c94; border: none; font-size: 18px; font-weight: 600;"
            "  padding: 0 4px; }"
            "#BrowseCrumb:pressed { color: #ffffff; }"
            "#BrowseCrumbCurrent { background: transparent; color: #ffffff; border: none; font-size: 18px; font-weight: 700;"
            "  padding: 0 4px; }"
            "#BrowseCrumbSeparator { background: transparent; color: #55555a; font-size: 20px; padding: 0 2px; }"));

    connect(m_pNavigator, &BrowseNavigator::changed, this, &WBrowseCrumbs::rebuild);
    rebuild();
}

void WBrowseCrumbs::rebuild() {
    // empty the trail
    while (QLayoutItem* pItem = m_pTrailLayout->takeAt(0)) {
        delete pItem->widget();
        delete pItem;
    }
    const QList<BrowseNavStep> steps = m_pNavigator->steps(); // the root first; the last one is where the user is
    m_pBack->setEnabled(m_pNavigator->canGoBack());

    // The labels share the room: the last one (where you are) gets the most
    const int room = std::max(200, m_pTrail->width() > 0 ? m_pTrail->width() - 20 : 560);
    const QFontMetrics metrics(font());
    const int separator = 22;
    const int perStep = std::max(90, room / static_cast<int>(steps.size()) - separator);

    auto addStep = [&](const QString& label, int depth, bool current) {
        auto* pButton = new QPushButton(
                metrics.elidedText(label, Qt::ElideMiddle, current ? perStep * 2 : perStep), m_pTrail);
        pButton->setObjectName(current ? QStringLiteral("BrowseCrumbCurrent") : QStringLiteral("BrowseCrumb"));
        pButton->setFocusPolicy(Qt::NoFocus);
        pButton->setFlat(true);
        pButton->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
        pButton->setCursor(Qt::PointingHandCursor);
        if (!current) {
            connect(pButton, &QPushButton::clicked, this, [this, depth]() {
                WOnScreenKeyboard::hideKeyboard();
                m_pNavigator->goToDepth(depth);
                WSearchLineEdit::dropFocusOfCurrent();
            });
        }
        m_pTrailLayout->addWidget(pButton);
    };
    auto addSeparator = [&]() {
        auto* pLabel = new QLabel(QStringLiteral("›"), m_pTrail);
        pLabel->setObjectName(QStringLiteral("BrowseCrumbSeparator"));
        m_pTrailLayout->addWidget(pLabel);
    };

    for (int i = 0; i < steps.size(); ++i) {
        if (i > 0) {
            addSeparator();
        }
        addStep(steps.at(i).label, steps.at(i).depth, i == steps.size() - 1);
    }
    m_pTrailLayout->addStretch(1);
}

void WBrowseCrumbs::showEvent(QShowEvent* pEvent) {
    QWidget::showEvent(pEvent);
    // Browse was opened: put the page that belongs to where the user left off on screen
    m_pNavigator->showCurrent();
}

void WBrowseCrumbs::resizeEvent(QResizeEvent* pEvent) {
    QWidget::resizeEvent(pEvent);
    rebuild();
}
