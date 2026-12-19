#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>

class BrowseNavigator;

/// One row of a Browse page: a source (a USB drive), a database (Rekordbox, Serato), a category (Playlists, Artists...),
/// or an item in one (an artist, a playlist).
struct BrowseNavEntry {
    QString label;
    QString detail; // grey text at the right (a count)
    QString key;    // identifies the entry among its siblings
    bool leaf = false; // opens a track list instead of another page
    QString icon;      // the picture at the left ("usb", "artists", ... see browsenavicons.h)
    QString ejectPath; // a drive that can be taken out: its path (the row gets an eject button)
    // A heading that splits a page into parts ("External Drives"): not a row to open. It can have a small button at its right.
    bool header = false;
    QString actionLabel; // the button's text ("Refresh")
    QString actionKey;   // what the button asks for (see BrowseNavigator::triggerAction())
    // A grey line saying a part is empty ("None found"): not a row to open either
    bool placeholder = false;
    // Where a source is listed on the first page: empty = External Drives, "local" = Local Media
    QString section;
};

/// One step of the strip above the pages: its label, and how many steps of the way to keep when it is tapped (0 = the root).
struct BrowseNavStep {
    QString label;
    int depth;
};

/// What a library feature (Rekordbox, Serato...) offers the Browse navigation: the drives it found and, below each, the
/// pages down to a track list.
class BrowseNavProvider {
  public:
    virtual ~BrowseNavProvider() = default;
    virtual QString navName() const = 0; // "Rekordbox"
    /// The drives this feature can read. `key` is the drive's path: two providers with the same key are two databases on
    /// one drive.
    virtual QList<BrowseNavEntry> navSources() = 0;
    /// True while the drive's database is still to be read (then navPrepare() starts it and the provider tells the
    /// navigator, with providerChanged(), when it is done).
    virtual bool navNeedsPrepare(const QString& source) = 0;
    virtual void navPrepare(const QString& source) = 0;
    /// The rows of the page below `sub` (empty = the categories of the drive).
    virtual QList<BrowseNavEntry> navChildren(const QString& source, const QStringList& sub) = 0;
    /// Show the track list for the leaf `sub` (its last element is the leaf row's key).
    virtual void navOpen(const QString& source, const QStringList& sub, const QString& label) = 0;
    /// True when the step that names the provider ("Rekordbox") is left out of the strip, because it says nothing a
    /// person needs (the Computer's folders, the Tools).
    virtual bool navHidesStep() const {
        return false;
    }
    /// True for a provider that is the way into a drive only when no other provider knows it (the plain folders of a
    /// drive that has no Rekordbox or Serato library).
    virtual bool navFallback() const {
        return false;
    }

    void setNavigator(BrowseNavigator* pNavigator) {
        m_pNavigator = pNavigator;
    }

  protected:
    BrowseNavigator* m_pNavigator = nullptr;
};

/// The state of the nested Browse pages: Sources > (database) > category > item > track list. It only knows where the user
/// is; the providers know what is there. The list page (DlgBrowseNav) and the breadcrumb strip (WBrowseCrumbs) show it.
class BrowseNavigator : public QObject {
    Q_OBJECT
  public:
    /// The two pages Browse starts from: the places music is on (drives and the Computer), and the Tools (Auto DJ,
    /// History, Recordings). Each remembers where the user was in it.
    enum class Root { Sources,
        Tools };

    explicit BrowseNavigator(QObject* pParent = nullptr);

    void registerProvider(BrowseNavProvider* pProvider);
    /// What lists the Tools (it is not a source: no drive row).
    void setToolsProvider(BrowseNavProvider* pProvider);
    /// Tells whether the track list of the current leaf is still on screen (set by the Library).
    void setLeafShownCheck(std::function<bool()> check) {
        m_leafShown = std::move(check);
    }

    Root root() const {
        return m_root;
    }
    /// The steps of the strip, the root ("Sources" or "Tools") first; the last one is where the user is.
    QList<BrowseNavStep> steps() const;
    /// The rows of the page that match the filter (all of them when there is none).
    const QList<BrowseNavEntry>& entries() const {
        return m_shown;
    }
    /// What the rows are narrowed to (typed in the search box); empty after every step to another page.
    const QString& filter() const {
        return m_filter;
    }
    /// True when the page has enough rows that a search box helps (the short pages - the drives, the categories - have none).
    bool searchable() const;
    bool atTracks() const;
    bool isLoading() const {
        return m_loading;
    }
    bool canGoBack() const;

  public slots:
    void open(int index);
    void goBack();
    /// 0 = the sources; n = keep the first n steps.
    void goToDepth(int depth);
    /// The Browse tab was opened: make sure the page that belongs to the current step is what is on screen.
    void showCurrent();
    /// A provider's data changed (a drive was read, plugged in or removed).
    void providerChanged();
    /// Narrow the page's rows to those whose name has every word of `text` (in any case).
    void setFilter(const QString& text);
    /// A heading's button was tapped.
    void triggerAction(const QString& key);
    /// Go to the Sources or the Tools, where the user last was in it.
    void setRoot(Root root);
    /// Open one of the Tools by its key ("autodj", "history", "recordings").
    void showTool(const QString& key);

  signals:
    void changed();
    void showListPage();
    /// The "Refresh Drives" row was tapped: the drives should be read again.
    void refreshDrivesRequested();
    /// The user went from the Sources to the Tools or back.
    void rootChanged();

  private:
    enum class Kind { Source,
        Provider,
        Sub,
        Leaf };
    struct Frame {
        Kind kind;
        QString key;
        QString label;
    };

    void rebuild();
    void resetToolsFrames();
    void applyFilter();
    void pushProviderIfSingle();
    BrowseNavProvider* providerNamed(const QString& name) const;
    QList<BrowseNavProvider*> providersFor(const QString& source) const;
    bool hasNonFallbackSource(const QString& key) const;
    QString currentSource() const;
    BrowseNavProvider* currentProvider() const;
    QStringList currentSub() const;
    bool sourceExists(const QString& source) const;

    struct SavedPosition {
        QVector<Frame> frames;
        bool providerAuto = false;
        bool valid = false;
    };

    QList<BrowseNavProvider*> m_providers;
    BrowseNavProvider* m_pTools = nullptr;
    Root m_root = Root::Sources;
    SavedPosition m_saved[2]; // where the user was in each root while the other one is shown
    QVector<Frame> m_frames;
    QList<BrowseNavEntry> m_entries; // all the rows of the page
    QList<BrowseNavEntry> m_shown;   // the ones that match the filter
    QString m_filter;
    bool m_loading = false;
    bool m_providerAuto = false; // the database step was skipped (only one on the drive)
    std::function<bool()> m_leafShown;
};
