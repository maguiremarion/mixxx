#pragma once

#include <QObject>
#include <QString>

#include "library/basesqltablemodel.h"
#include "library/trackmodel.h"

class QModelIndex;

class BaseExternalPlaylistModel : public BaseSqlTableModel {
    Q_OBJECT
  public:
    BaseExternalPlaylistModel(QObject* pParent, TrackCollectionManager* pTrackCollectionManager,
                              const char* settingsNamespace, const QString& playlistsTable,
                              const QString& playlistTracksTable, QSharedPointer<BaseTrackCache> trackSource);

    ~BaseExternalPlaylistModel() override;

    /// `trackFilterSql` (optional) is a WHERE condition on the playlist's track rows (it can refer to `track_id`), e.g.
    /// "track_id IN (SELECT id FROM rekordbox_library WHERE artist = 'X')": only those tracks of the playlist are shown
    /// (the Browse navigation's Artists / Genres / Keys / BPM lists).
    void setPlaylist(const QString& path_name, const QString& trackFilterSql = QString());
    void setPlaylistById(int playlistId, const QString& trackFilterSql = QString());

    TrackPointer getTrack(const QModelIndex& index) const override;
    TrackId getTrackId(const QModelIndex& index) const override;
    QString getTrackLocation(const QModelIndex& index) const override;
    bool isColumnInternal(int column) override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    Capabilities getCapabilities() const override;
    QString modelKey(bool noSearch) const override;

  protected:
    virtual QString resolveLocation(const QString& nativeLocation) const;

  private:
    TrackId doGetTrackId(const TrackPointer& pTrack) const override;

    QString m_playlistsTable;
    QString m_playlistTracksTable;
    QSharedPointer<BaseTrackCache> m_trackSource;
    int m_currentPlaylistId;
    QString m_currentFilter;
    QHash<int, QString> m_searchTexts;
    int searchTextKey(int playlistId, const QString& filter) const;
};
