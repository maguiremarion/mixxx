#include "library/browsenav/browsenavicons.h"

#include <QHash>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QSvgRenderer>

#include "library/usbdriveicon.h"

namespace browsenav {

namespace {
constexpr int kSize = 96;
const QColor kInk(0xe5, 0xe6, 0xea);

QPixmap blank() {
    QPixmap pixmap(kSize, kSize);
    pixmap.fill(Qt::transparent);
    return pixmap;
}

QPainter* begin(QPixmap* pPixmap, QPainter* pPainter) {
    pPainter->begin(pPixmap);
    pPainter->setRenderHint(QPainter::Antialiasing, true);
    pPainter->setPen(Qt::NoPen);
    pPainter->setBrush(kInk);
    return pPainter;
}

// The glyphs are drawn on a 96 x 96 grid.
QPixmap drawArtist() {
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    painter.drawEllipse(QPointF(48, 30), 18, 18);
    QPainterPath shoulders;
    shoulders.moveTo(14, 86);
    shoulders.cubicTo(14, 56, 82, 56, 82, 86);
    shoulders.closeSubpath();
    painter.drawPath(shoulders);
    return pixmap;
}

QPixmap drawAlbum() {
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    painter.drawEllipse(QPointF(48, 48), 38, 38);
    painter.setCompositionMode(QPainter::CompositionMode_Clear);
    painter.drawEllipse(QPointF(48, 48), 12, 12);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter.setBrush(kInk);
    painter.drawEllipse(QPointF(48, 48), 4, 4);
    return pixmap;
}

QPixmap drawGenre() {
    // a price tag: a rounded block with a point at the left and a hole
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    QPainterPath tag;
    tag.moveTo(8, 48);
    tag.lineTo(30, 22);
    tag.lineTo(84, 22);
    tag.lineTo(84, 74);
    tag.lineTo(30, 74);
    tag.closeSubpath();
    painter.drawPath(tag);
    painter.setCompositionMode(QPainter::CompositionMode_Clear);
    painter.drawEllipse(QPointF(32, 48), 7, 7);
    return pixmap;
}

QPixmap drawKey() {
    // The key wheel that marks the key in the deck's sidebar (skins/RVDix/icons/key_note.svg): a ring of 12 segments, the
    // one for the key lit
    static const QByteArray kSvg = QByteArrayLiteral(
            "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 20 20'>"
            "<g transform='rotate(-90 10 10)' fill='none'>"
            "<circle cx='10' cy='10' r='7.4' stroke='#e5e6ea' stroke-opacity='0.4' stroke-width='3.4' "
            "stroke-dasharray='2.37 1.50'/>"
            "<circle cx='10' cy='10' r='7.4' stroke='#e5e6ea' stroke-width='3.4' stroke-dasharray='2.37 44.12'/>"
            "</g></svg>");
    QPixmap pixmap = blank();
    QPainter painter(&pixmap);
    QSvgRenderer renderer(kSvg);
    renderer.render(&painter);
    return pixmap;
}

QPixmap drawBpm() {
    // a metronome: a tall trapezoid with a swinging arm
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    QPainterPath body;
    body.moveTo(10, 88);
    body.lineTo(34, 8);
    body.lineTo(62, 8);
    body.lineTo(86, 88);
    body.closeSubpath();
    painter.drawPath(body);
    painter.setCompositionMode(QPainter::CompositionMode_Clear);
    QPen arm(Qt::black, 7, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(arm);
    painter.drawLine(QPointF(48, 76), QPointF(64, 26));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(QPointF(60, 38), 7, 7);
    return pixmap;
}

QPixmap drawNote() {
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    painter.drawEllipse(QPointF(32, 72), 16, 12);
    painter.drawRect(QRectF(44, 14, 8, 58));
    QPainterPath flag;
    flag.moveTo(52, 14);
    flag.cubicTo(52, 32, 78, 34, 74, 56);
    flag.cubicTo(70, 42, 56, 40, 52, 36);
    flag.closeSubpath();
    painter.drawPath(flag);
    return pixmap;
}

QPixmap drawPlaylist() {
    // three lines of a list, each with its dot
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    for (int i = 0; i < 3; ++i) {
        const qreal y = 22 + i * 24;
        painter.drawEllipse(QPointF(14, y), 6, 6);
        painter.drawRect(QRectF(28, y - 5, 56, 10));
    }
    return pixmap;
}

QPixmap drawFolder() {
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    QPainterPath folder;
    folder.moveTo(8, 24);
    folder.lineTo(36, 24);
    folder.lineTo(44, 34);
    folder.lineTo(88, 34);
    folder.lineTo(88, 78);
    folder.lineTo(8, 78);
    folder.closeSubpath();
    painter.drawPath(folder);
    return pixmap;
}

QPixmap drawCrate() {
    // a crate of records: a box with a slot
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    painter.drawRect(QRectF(8, 30, 80, 52));
    painter.setCompositionMode(QPainter::CompositionMode_Clear);
    painter.drawRect(QRectF(30, 44, 36, 8));
    return pixmap;
}

QPixmap drawComputer() {
    // a monitor on its stand
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    painter.drawRect(QRectF(8, 14, 80, 52));
    painter.setCompositionMode(QPainter::CompositionMode_Clear);
    painter.drawRect(QRectF(15, 21, 66, 38));
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter.setBrush(kInk);
    painter.drawRect(QRectF(40, 66, 16, 10));
    painter.drawRect(QRectF(24, 76, 48, 8));
    return pixmap;
}

QPixmap drawAutoDj() {
    // a play queue: a play triangle, and the lines waiting after it
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    QPainterPath play;
    play.moveTo(8, 18);
    play.lineTo(8, 58);
    play.lineTo(40, 38);
    play.closeSubpath();
    painter.drawPath(play);
    painter.drawRect(QRectF(50, 22, 38, 10));
    painter.drawRect(QRectF(50, 44, 38, 10));
    painter.drawRect(QRectF(8, 68, 80, 10));
    return pixmap;
}

QPixmap drawHistory() {
    // a clock face
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    painter.drawEllipse(QPointF(48, 48), 40, 40);
    painter.setCompositionMode(QPainter::CompositionMode_Clear);
    painter.drawEllipse(QPointF(48, 48), 31, 31);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter.setBrush(kInk);
    painter.drawRect(QRectF(45, 22, 6, 29));
    painter.drawRect(QRectF(45, 45, 24, 6));
    return pixmap;
}

QPixmap drawRefresh() {
    // the "again" arrow, a character of the font: ↻
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    QFont font = painter.font();
    font.setPixelSize(104);
    painter.setFont(font);
    painter.setPen(kInk);
    painter.drawText(QRectF(0, -6, kSize, kSize), Qt::AlignCenter, QString(QChar(0x21BB)));
    return pixmap;
}

QPixmap drawRecordings() {
    // a record ring with its dot
    QPixmap pixmap = blank();
    QPainter painter;
    begin(&pixmap, &painter);
    painter.drawEllipse(QPointF(48, 48), 40, 40);
    painter.setCompositionMode(QPainter::CompositionMode_Clear);
    painter.drawEllipse(QPointF(48, 48), 31, 31);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter.setBrush(kInk);
    painter.drawEllipse(QPointF(48, 48), 19, 19);
    return pixmap;
}
} // namespace

QIcon iconFor(const QString& name) {
    static QHash<QString, QIcon> cache;
    if (cache.contains(name)) {
        return cache.value(name);
    }
    QIcon icon;
    if (name == QLatin1String("usb")) {
        icon = usbDriveIcon();
    } else if (name == QLatin1String("rekordbox")) {
        icon = QIcon(QStringLiteral(":/images/library/ic_library_rekordbox.svg"));
    } else if (name == QLatin1String("serato")) {
        icon = QIcon(QStringLiteral(":/images/library/ic_library_serato.svg"));
    } else if (name == QLatin1String("artists")) {
        icon = QIcon(drawArtist());
    } else if (name == QLatin1String("albums")) {
        icon = QIcon(drawAlbum());
    } else if (name == QLatin1String("genres")) {
        icon = QIcon(drawGenre());
    } else if (name == QLatin1String("keys")) {
        icon = QIcon(drawKey());
    } else if (name == QLatin1String("bpm")) {
        icon = QIcon(drawBpm());
    } else if (name == QLatin1String("all")) {
        icon = QIcon(drawNote());
    } else if (name == QLatin1String("playlists") || name == QLatin1String("playlist")) {
        icon = QIcon(drawPlaylist());
    } else if (name == QLatin1String("crates")) {
        icon = QIcon(drawCrate());
    } else if (name == QLatin1String("folder")) {
        icon = QIcon(drawFolder());
    } else if (name == QLatin1String("computer")) {
        icon = QIcon(drawComputer());
    } else if (name == QLatin1String("autodj")) {
        icon = QIcon(drawAutoDj());
    } else if (name == QLatin1String("history")) {
        icon = QIcon(drawHistory());
    } else if (name == QLatin1String("recordings")) {
        icon = QIcon(drawRecordings());
    } else if (name == QLatin1String("refresh")) {
        icon = QIcon(drawRefresh());
    }
    cache.insert(name, icon);
    return icon;
}

} // namespace browsenav
