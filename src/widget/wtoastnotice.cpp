#include "widget/wtoastnotice.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>

#include "moc_wtoastnotice.cpp"

namespace {

constexpr int kIconSize = 22;
constexpr int kMarginFromEdge = 12;
// just under the top bar, like the "audio device disconnected" box
constexpr int kTopOffset = 56;

QPixmap infoIcon(qreal devicePixelRatio) {
    QPixmap pixmap(static_cast<int>(kIconSize * devicePixelRatio), static_cast<int>(kIconSize * devicePixelRatio));
    pixmap.setDevicePixelRatio(devicePixelRatio);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0x34, 0x78, 0xf2));
    painter.drawEllipse(QRectF(0, 0, kIconSize, kIconSize));
    // The "i" is drawn, not typed: in a font the dot sits so close to the stem that it reads as an "l". A round dot,
    // a clear gap, then a plain stem.
    painter.setBrush(Qt::white);
    const double centerX = kIconSize / 2.0;
    const double stemWidth = kIconSize * 0.16;
    painter.drawEllipse(QPointF(centerX, kIconSize * 0.29), kIconSize * 0.10, kIconSize * 0.10);
    painter.drawRoundedRect(QRectF(centerX - stemWidth / 2.0, kIconSize * 0.45, stemWidth, kIconSize * 0.32), 0.8, 0.8);
    return pixmap;
}

} // namespace

WToastNotice::WToastNotice(QWidget* pMainWindow)
        : QFrame(pMainWindow,
                  Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus),
          m_pMainWindow(pMainWindow),
          m_pText(new QLabel(this)) {
    setObjectName(QStringLiteral("ToastNotice"));
    setAttribute(Qt::WA_ShowWithoutActivating);
    setFocusPolicy(Qt::NoFocus);
    // Flat and square, like the rest of the interface
    setStyleSheet(QStringLiteral(
            "#ToastNotice { background-color: #1c1c1c; border: 1px solid #3a3a42; }"
            "#ToastNotice QLabel { background-color: transparent; color: #e5e6ea; font-size: 16px; }"));

    auto* pLayout = new QHBoxLayout(this);
    pLayout->setContentsMargins(14, 12, 18, 12);
    pLayout->setSpacing(12);

    auto* pIcon = new QLabel(this);
    pIcon->setPixmap(infoIcon(devicePixelRatioF()));
    pIcon->setFixedSize(kIconSize, kIconSize);
    pLayout->addWidget(pIcon, 0, Qt::AlignTop);

    m_pText->setTextFormat(Qt::RichText);
    m_pText->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    pLayout->addWidget(m_pText, 1);

    m_hideTimer.setSingleShot(true);
    connect(&m_hideTimer, &QTimer::timeout, this, &QWidget::hide);
}

void WToastNotice::showNotice(const QString& title, const QString& detailsHtml, int timeoutMs) {
    m_pText->setText(QStringLiteral("<b>") + title.toHtmlEscaped() + QStringLiteral("</b><br>") + detailsHtml);
    layout()->activate();
    adjustSize();
    placeInCorner();
    show();
    raise();
    m_hideTimer.start(timeoutMs);
}

void WToastNotice::placeInCorner() {
    // The right-hand edge of the LIT part of the screen: the main window's contents margins already leave out the dead
    // strip behind the Pi's frame.
    const QRect lit = m_pMainWindow->contentsRect();
    move(m_pMainWindow->mapToGlobal(QPoint(lit.right() + 1 - width() - kMarginFromEdge, kTopOffset)));
}

void WToastNotice::mousePressEvent(QMouseEvent* pEvent) {
    // A tap anywhere on it puts it away at once
    m_hideTimer.stop();
    hide();
    pEvent->accept();
}
