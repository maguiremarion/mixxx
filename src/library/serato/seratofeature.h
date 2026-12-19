#pragma once
// seratofeature.h
// Created 2020-01-31 by Jan Holthuis
//
// This feature reads tracks and crates from removable Serato Libraries,
// either in the Music directory or on removable devices (USB drives, etc),
// by parsing the contents of the _Serato_ directory on each device.
//
// Most of the groundwork for this has been done here:
//
//      https://github.com/Holzhaus/serato-tags
//      https://github.com/Holzhaus/serato-tags/blob/main/scripts/database_v2.py

#include "library/browsenav/browsenavigator.h"
#include <QFuture>
#include <QFutureWatcher>

#include "library/baseexternallibraryfeature.h"
#include "util/parented_ptr.h"

class SeratoPlaylistModel;
class BaseTrackCache;

class SeratoFeature : public BaseExternalLibraryFeature, public BrowseNavProvider {
    Q_OBJECT
  public:
    SeratoFeature(Library* pLibrary, UserSettingsPointer pConfig);
    ~SeratoFeature() override;

    QVariant title() override;
    static bool isSupported();
    void bindLibraryWidget(WLibrary* libraryWidget,
            KeyboardEventFilter* keyboard) override;

    TreeItemModel* sidebarModel() const override;

    // BrowseNavProvider: the nested Browse pages (drive > Serato > Crates / Artists / ... > tracks)
    QString navName() const override;
    QList<BrowseNavEntry> navSources() override;
    bool navNeedsPrepare(const QString& source) override;
    void navPrepare(const QString& source) override;
    QList<BrowseNavEntry> navChildren(const QString& source, const QStringList& sub) override;
    void navOpen(const QString& source, const QStringList& sub, const QString& label) override;

  public slots:
    void activate() override;
    /// Look for Serato databases in the background without switching views (like
    /// RekordboxFeature::preloadDevices()), so a plugged-in drive shows up by itself.
    void preloadDatabases();
    void activateChild(const QModelIndex& index) override;
    void refreshLibraryModels();
    void onSeratoDatabasesFound();
    void onTracksFound();

  private slots:
    void htmlLinkClicked(const QUrl& link);

  private:
    QString formatRootViewHtml() const;
    TreeItem* navDatabaseItem(const QString& key) const;
    TreeItem* navCratesParent(TreeItem* pDatabase) const;
    void openPlaylist(const QString& playlist, const QString& trackFilterSql = QString());
    std::unique_ptr<BaseSqlTableModel> createPlaylistModelForPlaylist(
            const QVariant& data) override;

    parented_ptr<TreeItemModel> m_pSidebarModel;
    SeratoPlaylistModel* m_pSeratoPlaylistModel;

    QFutureWatcher<QList<TreeItem*>> m_databasesFutureWatcher;
    QFuture<QList<TreeItem*>> m_databasesFuture;
    QFutureWatcher<QString> m_tracksFutureWatcher;
    QFuture<QString> m_tracksFuture;
    QString m_title;
    // The database being read right now (empty = idle), and whether the Browse pages asked for it (then its tracks are not
    // put on screen when it is read)
    QString m_parsingDatabasePath;
    bool m_navPrepareOnly = false;

    QSharedPointer<BaseTrackCache> m_trackSource;
};
