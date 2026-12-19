#include "library/browsenav/dlgbrowsenav.h"

#include <QApplication>
#include <algorithm>
#include <QLabel>
#include <QListWidget>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QPainter>
#include <QScroller>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

#include "library/browsenav/browsenavicons.h"
#include "library/browsenav/browsenavigator.h"
#include "library/browsenav/driveeject.h"
#include "moc_dlgbrowsenav.cpp"
#include "widget/wonscreenkeyboard.h"
#include "widget/wsearchlineedit.h"

namespace {
constexpr int kRoleDetail = Qt::UserRole;
constexpr int kRoleIcon = Qt::UserRole + 1;
constexpr int kRoleEject = Qt::UserRole + 2;
constexpr int kRoleKind = Qt::UserRole + 3;   // 0 a row, 1 a heading, 2 a "none found" line
constexpr int kRoleAction = Qt::UserRole + 4; // a heading's button text
constexpr int kRoleActionKey = Qt::UserRole + 5;
constexpr int kKindRow = 0;
constexpr int kKindHeader = 1;
constexpr int kKindPlaceholder = 2;
constexpr int kHeaderHeight = 46;
constexpr int kActionWidth = 118;
constexpr int kRowHeight = 58;    // the height of a row in a list that scrolls
constexpr int kMinRowHeight = 52; // the least a row is made when a short list is stretched to fill the page
constexpr int kMaxRowHeight = 64;
constexpr int kChevronWidth = 34;
constexpr int kIconSize = 30;

constexpr int kEjectWidth = 54;

QFont rowFont(const QFont& base) {
    QFont font = base;
    font.setPixelSize(21);
    font.setWeight(QFont::DemiBold);
    return font;
}

/// Where the eject button of a drive row is: directly to the right of the drive's name (a finger-sized square), so it sits
/// by the name and not at the far end of the row. The name is shortened if it is so long that it would push the button
/// out of reach.
QRect ejectRect(const QRect& row, const QFont& baseFont, const QString& label, bool hasIcon) {
    const int labelLeft = row.left() + 20 + (hasIcon ? kIconSize + 16 : 0);
    const int maxLabel = std::max(120, row.width() - (labelLeft - row.left()) - kChevronWidth - kEjectWidth - 14 - 220);
    const int textWidth = std::min(maxLabel, QFontMetrics(rowFont(baseFont)).horizontalAdvance(label));
    return QRect(labelLeft + textWidth + 14, row.top() + 7, kEjectWidth, row.height() - 14);
}

/// Where the button at the right of a heading is (a finger-sized square with its label).
QRect actionRect(const QRect& row) {
    return QRect(row.right() - 16 - kActionWidth, row.top() + 7, kActionWidth, row.height() - 14);
}

/// A row: the name at the left, a grey count at the right, then a chevron.
class NavRowDelegate : public QStyledItemDelegate {
  public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override {
        if (index.data(kRoleKind).toInt() == kKindHeader) {
            return QSize(100, kHeaderHeight);
        }
        // set by the page: a short list (a drive's seven categories) has rows that fill the page exactly
        const int height = option.widget ? option.widget->property("rowHeight").toInt() : 0;
        return QSize(100, height > 0 ? height : kRowHeight);
    }

    void paint(QPainter* pPainter, const QStyleOptionViewItem& option, const QModelIndex& index) const override {
        const int kind = index.data(kRoleKind).toInt();
        if (kind == kKindHeader) {
            paintHeader(pPainter, option, index);
            return;
        }
        if (kind == kKindPlaceholder) {
            paintPlaceholder(pPainter, option, index);
            return;
        }
        pPainter->save();
        const QRect rect = option.rect;
        const bool pressed = option.state & QStyle::State_Selected;
        pPainter->fillRect(rect, pressed ? QColor(0x34, 0x78, 0xf2) : QColor(0x18, 0x18, 0x18));
        // a thin line between rows
        pPainter->fillRect(QRect(rect.left(), rect.bottom(), rect.width(), 1), QColor(0x2e, 0x2e, 0x34));

        const QFont font = rowFont(option.font);
        pPainter->setFont(font);
        pPainter->setPen(pressed ? Qt::white : QColor(0xe5, 0xe6, 0xea));
        const int pad = 20;
        const int chevronWidth = kChevronWidth;
        const QString detail = index.data(kRoleDetail).toString();
        const bool hasEject = !index.data(kRoleEject).toString().isEmpty();
        int labelLeft = rect.left() + pad;
        const QString iconName = index.data(kRoleIcon).toString();
        if (!iconName.isEmpty()) {
            const QIcon icon = browsenav::iconFor(iconName);
            icon.paint(pPainter, QRect(rect.left() + pad, rect.top() + (rect.height() - kIconSize) / 2, kIconSize, kIconSize));
            labelLeft += kIconSize + 16;
        }

        QFont detailFont = option.font;
        detailFont.setPixelSize(16);
        const QFontMetrics detailMetrics(detailFont);
        const int detailWidth = detail.isEmpty() ? 0 : detailMetrics.horizontalAdvance(detail) + 12;

        const QString fullLabel = index.data(Qt::DisplayRole).toString();
        const QRect button = hasEject ? ejectRect(rect, option.font, fullLabel, !iconName.isEmpty()) : QRect();
        // with an eject button the name ends where the button starts
        const int labelRight = hasEject ? button.left() - 14 : rect.right() - chevronWidth - detailWidth;
        const QRect labelRect(labelLeft, rect.top(), labelRight - labelLeft, rect.height());
        const QString label = QFontMetrics(font).elidedText(fullLabel, Qt::ElideRight, labelRect.width());
        pPainter->drawText(labelRect, Qt::AlignVCenter | Qt::AlignLeft, label);

        if (!detail.isEmpty()) {
            pPainter->setFont(detailFont);
            pPainter->setPen(pressed ? QColor(0xdd, 0xe8, 0xff) : QColor(0x8c, 0x8c, 0x94));
            pPainter->drawText(QRect(rect.right() - chevronWidth - detailWidth, rect.top(), detailWidth, rect.height()),
                    Qt::AlignVCenter | Qt::AlignRight,
                    detail);
        }
        if (hasEject) {
            // the eject button: a triangle over a bar, like the one in the classic list
            pPainter->setRenderHint(QPainter::Antialiasing, true);
            pPainter->setPen(QPen(QColor(0x3a, 0x3a, 0x3a), 1));
            pPainter->setBrush(QColor(0x26, 0x26, 0x26));
            pPainter->drawRect(button.adjusted(0, 0, -1, -1));
            const QPointF c = button.center();
            const qreal w = 8.0;
            pPainter->setPen(Qt::NoPen);
            pPainter->setBrush(QColor(0xe5, 0xe6, 0xea));
            pPainter->drawPolygon(QPolygonF{QPointF(c.x(), c.y() - 8),
                    QPointF(c.x() - w, c.y() + 1),
                    QPointF(c.x() + w, c.y() + 1)});
            pPainter->drawRect(QRectF(c.x() - w, c.y() + 4, 2 * w, 3));
        }
        QFont chevronFont = option.font;
        chevronFont.setPixelSize(28);
        pPainter->setFont(chevronFont);
        pPainter->setPen(pressed ? Qt::white : QColor(0x8c, 0x8c, 0x94));
        pPainter->drawText(QRect(rect.right() - chevronWidth, rect.top(), chevronWidth - 8, rect.height()),
                Qt::AlignVCenter | Qt::AlignRight,
                QStringLiteral("›"));
        pPainter->restore();
    }

  private:
    // A heading: "External Drives", a little lighter than the rows, with its button at the right
    static void paintHeader(QPainter* pPainter, const QStyleOptionViewItem& option, const QModelIndex& index) {
        pPainter->save();
        const QRect rect = option.rect;
        pPainter->fillRect(rect, QColor(0x22, 0x22, 0x28));
        pPainter->fillRect(QRect(rect.left(), rect.bottom(), rect.width(), 1), QColor(0x3a, 0x3a, 0x42));
        QFont font = option.font;
        font.setPixelSize(15);
        font.setWeight(QFont::Bold);
        font.setLetterSpacing(QFont::AbsoluteSpacing, 1.0);
        pPainter->setFont(font);
        pPainter->setPen(QColor(0xa8, 0xa8, 0xb2));
        pPainter->drawText(QRect(rect.left() + 20, rect.top(), rect.width() - 40 - kActionWidth, rect.height()),
                Qt::AlignVCenter | Qt::AlignLeft,
                index.data(Qt::DisplayRole).toString().toUpper());
        const QString action = index.data(kRoleAction).toString();
        if (!action.isEmpty()) {
            const QRect button = actionRect(rect);
            pPainter->setPen(QPen(QColor(0x3a, 0x3a, 0x3a), 1));
            pPainter->setBrush(QColor(0x26, 0x26, 0x26));
            pPainter->drawRect(button.adjusted(0, 0, -1, -1));
            QFont buttonFont = option.font;
            buttonFont.setPixelSize(15);
            buttonFont.setWeight(QFont::DemiBold);
            pPainter->setFont(buttonFont);
            pPainter->setPen(QColor(0xe5, 0xe6, 0xea));
            // the refresh arrow, then the label, the two together centred in the button
            constexpr int kButtonIcon = 20;
            constexpr int kIconGap = 8;
            const QString text = action.toUpper();
            const int textWidth = QFontMetrics(buttonFont).horizontalAdvance(text);
            const int left = button.left() + (button.width() - (kButtonIcon + kIconGap + textWidth)) / 2;
            browsenav::iconFor(QStringLiteral("refresh"))
                    .paint(pPainter, QRect(left, button.top() + (button.height() - kButtonIcon) / 2, kButtonIcon, kButtonIcon));
            pPainter->drawText(QRect(left + kButtonIcon + kIconGap, button.top(), textWidth + 4, button.height()),
                    Qt::AlignVCenter | Qt::AlignLeft,
                    text);
        }
        pPainter->restore();
    }

    // "None found": a grey line where the rows would be
    static void paintPlaceholder(QPainter* pPainter, const QStyleOptionViewItem& option, const QModelIndex& index) {
        pPainter->save();
        const QRect rect = option.rect;
        pPainter->fillRect(rect, QColor(0x18, 0x18, 0x18));
        pPainter->fillRect(QRect(rect.left(), rect.bottom(), rect.width(), 1), QColor(0x2e, 0x2e, 0x34));
        QFont font = rowFont(option.font);
        font.setWeight(QFont::Normal);
        font.setItalic(true);
        pPainter->setFont(font);
        pPainter->setPen(QColor(0x70, 0x70, 0x78));
        pPainter->drawText(rect.adjusted(20, 0, -20, 0), Qt::AlignVCenter | Qt::AlignLeft, index.data(Qt::DisplayRole).toString());
        pPainter->restore();
    }
};
} // namespace

DlgBrowseNav::DlgBrowseNav(QWidget* pParent, BrowseNavigator* pNavigator)
        : QWidget(pParent),
          m_pNavigator(pNavigator),
          m_pList(new QListWidget(this)),
          m_pMessage(new QLabel(this)) {
    setObjectName(QStringLiteral("BrowseNavPage"));
    auto* pLayout = new QVBoxLayout(this);
    pLayout->setContentsMargins(0, 0, 0, 0);
    pLayout->setSpacing(0);

    m_pList->setObjectName(QStringLiteral("BrowseNavList"));
    m_pList->setFrameShape(QFrame::NoFrame);
    m_pList->setItemDelegate(new NavRowDelegate(m_pList));
    m_pList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_pList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_pList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pList->setFocusPolicy(Qt::NoFocus);
    // The finger scrolls the list (a tap still picks a row)
    QScroller::grabGesture(m_pList->viewport(), QScroller::LeftMouseButtonGesture);
    // (no scroll bar rules here: the skin's library scroll bar - 24 px, as in the track tables - applies to this list too)
    updateSearchLine();
    // Where the finger last touched the list, to tell a tap on a drive's eject button from a tap on its row
    m_pList->viewport()->installEventFilter(this);
    pLayout->addWidget(m_pList);

    m_pMessage->setObjectName(QStringLiteral("BrowseNavMessage"));
    m_pMessage->setAlignment(Qt::AlignCenter);
    m_pMessage->setWordWrap(true);
    m_pMessage->setStyleSheet(QStringLiteral(
            "QLabel { background-color: #181818; color: #8c8c94; font-size: 22px; padding: 40px; }"));
    pLayout->addWidget(m_pMessage);

    connect(m_pList, &QListWidget::itemClicked, this, [this](QListWidgetItem* pItem) {
        const int kind = pItem->data(kRoleKind).toInt();
        if (kind == kKindHeader) {
            // only the heading's button does something
            if (actionRect(m_pList->visualItemRect(pItem)).contains(m_lastTouch)) {
                m_pNavigator->triggerAction(pItem->data(kRoleActionKey).toString());
            }
            return;
        }
        if (kind == kKindPlaceholder) {
            return;
        }
        const QString ejectPath = pItem->data(kRoleEject).toString();
        if (!ejectPath.isEmpty()) {
            const QRect button = ejectRect(m_pList->visualItemRect(pItem),
                    m_pList->font(),
                    pItem->text(),
                    !pItem->data(kRoleIcon).toString().isEmpty());
            if (button.contains(m_lastTouch)) {
                // Beside the button, like the classic list says what is happening
                browsenav::ejectDrive(this, ejectPath, m_pList->viewport()->mapTo(window(), button.topRight()) + QPoint(10, 0));
                return;
            }
        }
        // Picking a row (an album, a playlist...) closes the on-screen keyboard if the search box had it open, and the
        // cursor leaves the search box (the next page's box would otherwise keep it).
        WOnScreenKeyboard::hideKeyboard();
        m_pNavigator->open(m_pList->row(pItem));
        // (after open(): the row picked is the one that was on screen, whatever the search was about to do)
        WSearchLineEdit::dropFocusOfCurrent();
    });
    connect(m_pNavigator, &BrowseNavigator::changed, this, &DlgBrowseNav::rebuild);
    rebuild();
}

void DlgBrowseNav::updateSearchLine() {
    // A solid line along the top of the list, under the search bar, so the first row does not run into it. Only on the
    // pages that have the search bar.
    const bool line = m_pNavigator->searchable();
    if (line == m_searchLineShown && !m_pList->styleSheet().isEmpty()) {
        return;
    }
    m_searchLineShown = line;
    m_pList->setStyleSheet(line
                    ? QStringLiteral("QListWidget { background-color: #181818; border: none; border-top: 2px solid #5a5a64; "
                                     "outline: 0; }")
                    : QStringLiteral("QListWidget { background-color: #181818; border: none; outline: 0; }"));
}

void DlgBrowseNav::rebuild() {
    updateSearchLine();
    const QList<BrowseNavEntry>& entries = m_pNavigator->entries();
    m_pList->clear();
    for (const BrowseNavEntry& entry : entries) {
        auto* pItem = new QListWidgetItem(entry.label);
        pItem->setData(kRoleDetail, entry.detail);
        pItem->setData(kRoleIcon, entry.icon);
        pItem->setData(kRoleEject, entry.ejectPath);
        pItem->setData(kRoleKind, entry.header ? kKindHeader : entry.placeholder ? kKindPlaceholder : kKindRow);
        pItem->setData(kRoleAction, entry.actionLabel);
        pItem->setData(kRoleActionKey, entry.actionKey);
        if (entry.header || entry.placeholder) {
            pItem->setFlags(Qt::ItemIsEnabled); // nothing to select (a heading's button still takes a tap)
        }
        m_pList->addItem(pItem);
    }
    QString message;
    if (m_pNavigator->isLoading()) {
        message = tr("Reading drive...");
    } else if (entries.isEmpty()) {
        message = !m_pNavigator->filter().isEmpty()
                ? tr("No matches.")
                : m_pNavigator->canGoBack()
                ? tr("Nothing here.")
                : tr("No music sources found.\nPlug in a USB drive with a Rekordbox or Serato library.");
    }
    m_pMessage->setText(message);
    m_pMessage->setVisible(!message.isEmpty());
    m_pList->setVisible(message.isEmpty());
    updateRowHeight();
}

bool DlgBrowseNav::eventFilter(QObject* pObj, QEvent* pEvent) {
    if (pObj == m_pList->viewport() &&
            (pEvent->type() == QEvent::MouseButtonPress || pEvent->type() == QEvent::MouseButtonRelease)) {
        m_lastTouch = static_cast<QMouseEvent*>(pEvent)->position().toPoint();
    }
    return QWidget::eventFilter(pObj, pEvent);
}

void DlgBrowseNav::updateRowHeight() {
    // (the headings keep their own height: the rows share what is left)
    int rows = 0;
    int headers = 0;
    for (int i = 0; i < m_pList->count(); ++i) {
        if (m_pList->item(i)->data(kRoleKind).toInt() == kKindHeader) {
            ++headers;
        } else {
            ++rows;
        }
    }
    const int page = m_pList->viewport()->height() - headers * kHeaderHeight;
    int height = kRowHeight;
    if (rows > 0 && page > 0 && rows * kMinRowHeight <= page) {
        // They all fit: make them share the page's height, so there is neither a gap under them nor a scroll bar
        height = std::clamp(page / rows, kMinRowHeight, kMaxRowHeight);
    }
    if (m_pList->property("rowHeight").toInt() != height) {
        m_pList->setProperty("rowHeight", height);
        m_pList->doItemsLayout();
    }
}

void DlgBrowseNav::resizeEvent(QResizeEvent* pEvent) {
    QWidget::resizeEvent(pEvent);
    updateRowHeight();
}

void DlgBrowseNav::showEvent(QShowEvent* pEvent) {
    QWidget::showEvent(pEvent);
    updateRowHeight();
}

void DlgBrowseNav::onShow() {
    rebuild();
}

void DlgBrowseNav::onSearch(const QString& text) {
    m_pNavigator->setFilter(text);
}

bool DlgBrowseNav::hasFocus() const {
    return QWidget::hasFocus();
}

void DlgBrowseNav::setFocus() {
    QWidget::setFocus();
}
