#include "waveform/waveformmarklabel.h"

#include <QBrush>
#include <QFontMetrics>
#include <QPainter>
#include <QPen>

#include "util/math.h"

int WaveformMarkLabel::flagHeight(const QFontMetrics& fontMetrics, const QString& text) {
    return text.size() == 1 ? fontMetrics.capHeight() + 5 : fontMetrics.height() + 2;
}

void WaveformMarkLabel::prerender(QPointF bottomLeft,
        const QPixmap& icon,
        QString text,
        const QFont& font,
        QColor textColor,
        QColor backgroundColor,
        float widgetWidth,
        double scaleFactor,
        QColor outlineColor) {
    if (text.isEmpty() && icon.isNull()) {
        clear();
        return;
    }

    m_text = text;
    QFontMetrics fontMetrics(font);
    constexpr int padding = 2;

    QRectF pixmapRect;
    pixmapRect = fontMetrics.boundingRect(text);
    float availableWidthForText;
    if (icon.isNull()) {
        pixmapRect.setWidth(padding + pixmapRect.width() + padding);
        availableWidthForText = widgetWidth - padding * 2;
    } else {
        pixmapRect.setWidth(padding + icon.width() + padding + pixmapRect.width() + padding);
        availableWidthForText = widgetWidth - padding * 3;
    }
    // Elide extremely long labels
    if (pixmapRect.width() > widgetWidth) {
        text = fontMetrics.elidedText(
                text, Qt::ElideRight, static_cast<int>(availableWidthForText));
        pixmapRect.setWidth(widgetWidth);
    }
    const bool flagStyle = outlineColor.isValid();
    if (flagStyle) {
        pixmapRect.setHeight(flagHeight(fontMetrics, text));
        pixmapRect.setWidth(math_max(pixmapRect.width(), pixmapRect.height()));
    } else {
        pixmapRect.setHeight(math_max(fontMetrics.height(), icon.height()));
    }

    // pixmapRect has a top left of (0,0) for rendering to m_pixmap.
    // m_areaRect is the same size but shifted to the coordinates of the widget.
    m_areaRect = pixmapRect;
    QPointF topLeft = QPointF(bottomLeft.x(),
            bottomLeft.y() - pixmapRect.height());
    m_areaRect.moveTo(topLeft);

    if (m_areaRect.right() > widgetWidth) {
        m_areaRect.setLeft(widgetWidth - m_areaRect.width());
    }

    m_pixmap = QPixmap(static_cast<int>(pixmapRect.width() * scaleFactor),
            static_cast<int>(pixmapRect.height() * scaleFactor));
    m_pixmap.setDevicePixelRatio(scaleFactor);
    m_pixmap.fill(Qt::transparent);

    QPainter painter(&m_pixmap);

    painter.setBrush(QBrush(backgroundColor));
    if (outlineColor.isValid()) {
        // a thin outline just inside the label, so it shows against any waveform colour
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(QPen(outlineColor, 1.0));
        painter.drawRoundedRect(QRectF(0.5, 0.5, pixmapRect.width() - 1.0, pixmapRect.height() - 1.0), 2.0, 2.0);
        painter.setRenderHint(QPainter::Antialiasing, false);
    } else {
        painter.setPen(QColor(Qt::transparent));
        painter.drawRoundedRect(QRectF(0, 0, pixmapRect.width(), pixmapRect.height()), 2.0, 2.0);
    }

    if (!icon.isNull()) {
        QPointF iconTopLeft = pixmapRect.topLeft();
        iconTopLeft.setX(iconTopLeft.x() + padding);
        painter.drawPixmap(iconTopLeft, icon);
    }

    if (!text.isEmpty()) {
        QPointF textBottomLeft;
        if (flagStyle) {
            // centred both ways: a single letter by its capital height (the line's own height has room for descenders,
            // which would leave the letter up against the top)
            textBottomLeft.setX((pixmapRect.width() - fontMetrics.horizontalAdvance(text)) / 2.0);
            textBottomLeft.setY(text.size() == 1
                            ? (pixmapRect.height() + fontMetrics.capHeight() + 1) / 2
                            : fontMetrics.ascent() + 1);
        } else {
            textBottomLeft.setX(icon.width() + padding);
            textBottomLeft.setY(fontMetrics.ascent());
        }
        painter.setFont(font);
        painter.setPen(textColor);
        painter.drawText(textBottomLeft, text);
    }
};

void WaveformMarkLabel::draw(QPainter* pPainter) {
    pPainter->drawPixmap(m_areaRect.topLeft(), m_pixmap);
}
