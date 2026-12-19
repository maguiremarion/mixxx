#pragma once

#include <QList>
#include <QSqlDatabase>
#include <QString>

#include "library/browsenav/browsenavigator.h"

/// What the Rekordbox and Serato providers of the Browse pages share: the lists of artists / albums / genres / keys / BPM
/// ranges read from a drive's tracks, the filter for the tracks of one of them, and how rows are put in order.
namespace browsenav {

/// The id of the playlist called `name` (the drive's "All Tracks" is named after the drive's database), or -1.
int playlistIdForName(QSqlDatabase& database, const QString& playlistsTable, const QString& name);

/// How many tracks the playlist has.
int trackCount(QSqlDatabase& database, const QString& playlistTracksTable, int playlistId);

/// How many rows valueList() has for the category (how many artists, albums, genres, keys or BPM ranges the drive has).
int valueCount(QSqlDatabase& database,
        const QString& libraryTable,
        const QString& playlistTracksTable,
        int playlistId,
        const QString& category);

/// The rows of "artists", "albums", "genres", "keys" or "bpm" for the tracks of a playlist, in order, each with its count.
/// A row's key is what filterPredicate() takes.
QList<BrowseNavEntry> valueList(QSqlDatabase& database,
        const QString& libraryTable,
        const QString& playlistTracksTable,
        int playlistId,
        const QString& category);

/// The condition (on `track_id`) that keeps only the tracks of one row of valueList(), for
/// BaseExternalPlaylistModel::setPlaylist(). Empty when `category` is not one of the lists.
QString filterPredicate(QSqlDatabase& database,
        const QString& libraryTable,
        const QString& category,
        const QString& value);

/// Names in the order a person expects: case does not matter, "Track 2" before "Track 10". Folders first when asked.
void sortEntries(QList<BrowseNavEntry>* pEntries, bool foldersFirst);

} // namespace browsenav
