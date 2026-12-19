#pragma once

#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QPixmap>
#include <QString>
#include <QRectF>

class QPainter;

// WaveformMarkLabel renders the label for a WaveformMark to an offscreen buffer
// and calculates its area. This allows the areas of all WaveformMarkLabels
// to be compared so overlapping labels are not drawn.
class WaveformMarkLabel {
  public:
    WaveformMarkLabel() {};

    // Render the label to an internal QPixmap buffer. With an outline colour the label is a small solid box (see flagHeight()).
    void prerender(QPointF bottomLeft,
            const QPixmap& icon,
            QString text,
            const QFont& font,
            QColor textColor,
            QColor backgroundColor,
            float widgetWidth,
            double scaleFactor,
            QColor outlineColor = QColor());

    /// The height of a flag (a label drawn with an outline): a capital letter or digit with a pixel or two of room above
    /// and below it, or the whole line of a longer text with the same. The letter is centred in it by its cap height.
    static int flagHeight(const QFontMetrics& fontMetrics, const QString& text);

    // Draw the prerendered pixmap
    void draw(QPainter* pPainter);

    QRectF area() const {
        return m_areaRect;
    };

    void setAreaRect(const QRectF& areaRect) {
        m_areaRect = areaRect;
    }

    bool intersects(const QRectF& other) const {
        return m_areaRect.intersects(other);
    }

    bool intersects(const WaveformMarkLabel& other) const {
        return intersects(other.area());
    }

    void clear() {
        m_text = QString();
        m_pixmap = QPixmap();
        m_areaRect = QRectF();
    }

  private:
    QPixmap m_icon;
    QString m_text;
    QFont m_font;
    QColor m_textColor;
    QColor m_backgroundColor;

    QPixmap m_pixmap;
    QRectF m_areaRect;
};
