#include "library/browsenav/browsenavsql.h"

#include <QCollator>
#include <QMap>
#include <QSqlQuery>
#include <algorithm>

#include "library/queryutil.h"
#include "track/keyutils.h"

namespace browsenav {

namespace {
QCollator makeCollator() {
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    collator.setIgnorePunctuation(false);
    return collator;
}

/// Where a key sits on the Lancelot (Camelot) wheel: 1A, 1B, 2A, 2B, ... 12B. Keys that are not on it come last.
int lancelotOrder(int keyId) {
    if (keyId <= 0) {
        return 1000;
    }
    const QString lancelot = KeyUtils::keyToString(
            static_cast<mixxx::track::io::key::ChromaticKey>(keyId), KeyUtils::KeyNotation::Lancelot);
    bool ok = false;
    const int number = lancelot.left(lancelot.size() - 1).toInt(&ok);
    if (!ok) {
        return 1000;
    }
    return number * 2 + (lancelot.endsWith(QLatin1Char('B')) ? 1 : 0);
}
} // namespace

int playlistIdForName(QSqlDatabase& database, const QString& playlistsTable, const QString& name) {
    QSqlQuery query(database);
    query.prepare("SELECT id FROM " + playlistsTable + " WHERE name=:name");
    query.bindValue(":name", name);
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return -1;
}

int trackCount(QSqlDatabase& database, const QString& playlistTracksTable, int playlistId) {
    QSqlQuery query(database);
    query.prepare("SELECT COUNT(*) FROM " + playlistTracksTable + " WHERE playlist_id=:pid");
    query.bindValue(":pid", playlistId);
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

int valueCount(QSqlDatabase& database,
        const QString& libraryTable,
        const QString& playlistTracksTable,
        int playlistId,
        const QString& category) {
    if (category == QLatin1String("keys") || category == QLatin1String("bpm")) {
        return valueList(database, libraryTable, playlistTracksTable, playlistId, category).size();
    }
    const QString column = category == QLatin1String("artists")
            ? QStringLiteral("artist")
            : (category == QLatin1String("albums") ? QStringLiteral("album") : QStringLiteral("genre"));
    QSqlQuery query(database);
    query.prepare(QStringLiteral("SELECT COUNT(DISTINCT l.%1) FROM %2 l JOIN %3 pt ON pt.track_id = l.id "
                                 "WHERE pt.playlist_id=:pid AND l.%1 IS NOT NULL AND l.%1 <> ''")
                          .arg(column, libraryTable, playlistTracksTable));
    query.bindValue(":pid", playlistId);
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

QList<BrowseNavEntry> valueList(QSqlDatabase& database,
        const QString& libraryTable,
        const QString& playlistTracksTable,
        int playlistId,
        const QString& category) {
    QList<BrowseNavEntry> out;
    QSqlQuery query(database);
    const QString from = QStringLiteral(" FROM %1 l JOIN %2 pt ON pt.track_id = l.id WHERE pt.playlist_id=:pid")
                                 .arg(libraryTable, playlistTracksTable);

    if (category == QLatin1String("keys")) {
        query.prepare("SELECT l.key_id, l.key, COUNT(*)" + from +
                " AND (l.key_id > 0 OR l.key <> '') GROUP BY l.key_id, l.key");
        query.bindValue(":pid", playlistId);
        if (!query.exec()) {
            return out;
        }
        // Shown as the player is set to show keys (Lancelot or the note names), in Lancelot order (1A, 1B, 2A ...); a drive
        // that spells one key two ways gets one row
        struct KeyRow {
            BrowseNavEntry entry;
            int order;
            int count;
        };
        QMap<QString, KeyRow> byKey;
        while (query.next()) {
            const int keyId = query.value(0).toInt();
            const QString text = query.value(1).toString();
            const QString filterKey = keyId > 0 ? QString(QStringLiteral("id:") + QString::number(keyId))
                                                : QString(QStringLiteral("txt:") + text);
            KeyRow& row = byKey[filterKey];
            if (row.entry.key.isEmpty()) {
                row.entry.key = filterKey;
                row.entry.label = keyId > 0
                        ? KeyUtils::keyToString(static_cast<mixxx::track::io::key::ChromaticKey>(keyId))
                        : text;
                row.entry.leaf = true;
                row.order = lancelotOrder(keyId);
                row.count = 0;
            }
            row.count += query.value(2).toInt();
        }
        QList<KeyRow> rows = byKey.values();
        const QCollator collator = makeCollator();
        std::sort(rows.begin(), rows.end(), [&collator](const KeyRow& a, const KeyRow& b) {
            if (a.order != b.order) {
                return a.order < b.order;
            }
            return collator.compare(a.entry.label, b.entry.label) < 0;
        });
        for (KeyRow& row : rows) {
            row.entry.detail = QString::number(row.count);
            out.append(row.entry);
        }
        return out;
    }

    if (category == QLatin1String("bpm")) {
        query.prepare("SELECT CAST(l.bpm / 10 AS INTEGER) * 10 AS lo, COUNT(*)" + from +
                " AND l.bpm > 0 GROUP BY lo ORDER BY lo");
        query.bindValue(":pid", playlistId);
        if (query.exec()) {
            while (query.next()) {
                const int low = query.value(0).toInt();
                BrowseNavEntry entry;
                entry.label = QString::number(low) + QStringLiteral(" – ") + QString::number(low + 9);
                entry.key = QString::number(low);
                entry.leaf = true;
                entry.detail = query.value(1).toString();
                out.append(entry);
            }
        }
        return out;
    }

    // Artists, Albums, Genres: one row per name with its track count
    const QString column = category == QLatin1String("artists")
            ? QStringLiteral("artist")
            : (category == QLatin1String("albums") ? QStringLiteral("album") : QStringLiteral("genre"));
    query.prepare(QStringLiteral("SELECT l.%1, COUNT(*)").arg(column) + from +
            QStringLiteral(" AND l.%1 IS NOT NULL AND l.%1 <> '' GROUP BY l.%1").arg(column));
    query.bindValue(":pid", playlistId);
    if (query.exec()) {
        while (query.next()) {
            BrowseNavEntry entry;
            entry.label = query.value(0).toString();
            entry.key = entry.label;
            entry.leaf = true;
            entry.detail = query.value(1).toString();
            out.append(entry);
        }
    }
    sortEntries(&out, false);
    return out;
}

QString filterPredicate(QSqlDatabase& database,
        const QString& libraryTable,
        const QString& category,
        const QString& value) {
    FieldEscaper escaper(database);
    const QString inLibrary = QStringLiteral("track_id IN (SELECT id FROM ") + libraryTable + QStringLiteral(" WHERE ");
    if (category == QLatin1String("artists")) {
        return inLibrary + QStringLiteral("artist = ") + escaper.escapeString(value) + QStringLiteral(")");
    }
    if (category == QLatin1String("albums")) {
        return inLibrary + QStringLiteral("album = ") + escaper.escapeString(value) + QStringLiteral(")");
    }
    if (category == QLatin1String("genres")) {
        return inLibrary + QStringLiteral("genre = ") + escaper.escapeString(value) + QStringLiteral(")");
    }
    if (category == QLatin1String("keys")) {
        if (value.startsWith(QLatin1String("id:"))) {
            return inLibrary + QStringLiteral("key_id = ") + QString::number(value.mid(3).toInt()) + QStringLiteral(")");
        }
        return inLibrary + QStringLiteral("key = ") + escaper.escapeString(value.mid(4)) + QStringLiteral(")");
    }
    if (category == QLatin1String("bpm")) {
        const int low = value.toInt();
        return inLibrary + QStringLiteral("bpm >= ") + QString::number(low) + QStringLiteral(" AND bpm < ") +
                QString::number(low + 10) + QStringLiteral(")");
    }
    return QString();
}

void sortEntries(QList<BrowseNavEntry>* pEntries, bool foldersFirst) {
    const QCollator collator = makeCollator();
    std::stable_sort(pEntries->begin(),
            pEntries->end(),
            [&collator, foldersFirst](const BrowseNavEntry& a, const BrowseNavEntry& b) {
                if (foldersFirst && a.leaf != b.leaf) {
                    return !a.leaf; // folders before lists
                }
                return collator.compare(a.label, b.label) < 0;
            });
}

} // namespace browsenav
