#pragma once

#include <QIcon>
#include <QString>

namespace browsenav {

/// The little pictures on the Browse pages' rows: a USB stick for drives, the Rekordbox / Serato logos for the databases and
/// a flat white glyph for each category (playlists, artists, albums, genres, keys, BPM, all tracks, a folder, the computer, and the Tools: Auto DJ, History, Recordings). Drawn in
/// code, so they need no resource files. GUI thread only.
QIcon iconFor(const QString& name);

} // namespace browsenav
