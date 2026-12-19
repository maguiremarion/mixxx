#include "library/browsenav/browsenavigator.h"

#include <algorithm>

#include "moc_browsenavigator.cpp"

BrowseNavigator::BrowseNavigator(QObject* pParent)
        : QObject(pParent) {
}

void BrowseNavigator::registerProvider(BrowseNavProvider* pProvider) {
    if (!pProvider || m_providers.contains(pProvider)) {
        return;
    }
    pProvider->setNavigator(this);
    m_providers.append(pProvider);
}

namespace {
// The Tools are not a drive: the navigator lists them as a source of their own under this key
const QString kToolsSource = QStringLiteral("::tools::");
// The row at the end of the sources that reads the drives again (it opens nothing)
const QString kRefreshKey = QStringLiteral("::refresh::");
} // namespace

void BrowseNavigator::setToolsProvider(BrowseNavProvider* pProvider) {
    if (!pProvider) {
        return;
    }
    pProvider->setNavigator(this);
    m_pTools = pProvider;
}

QList<BrowseNavStep> BrowseNavigator::steps() const {
    QList<BrowseNavStep> result;
    result.append({m_root == Root::Tools ? tr("Tools") : tr("Sources"), 0});
    for (int i = 0; i < m_frames.size(); ++i) {
        const Frame& frame = m_frames.at(i);
        if (m_root == Root::Tools && i < 2) {
            continue; // the Tools' own two frames are the root
        }
        if (frame.kind == Kind::Provider && m_providerAuto) {
            const BrowseNavProvider* pProvider = providerNamed(frame.key);
            if (pProvider && pProvider->navHidesStep()) {
                continue;
            }
        }
        result.append({frame.label, i + 1});
    }
    return result;
}

bool BrowseNavigator::canGoBack() const {
    return m_frames.size() > (m_root == Root::Tools ? 2 : 0);
}

void BrowseNavigator::resetToolsFrames() {
    m_frames.clear();
    m_frames.append({Kind::Source, kToolsSource, tr("Tools")});
    if (m_pTools) {
        m_frames.append({Kind::Provider, m_pTools->navName(), m_pTools->navName()});
    }
    m_providerAuto = true;
}

void BrowseNavigator::setRoot(Root root) {
    if (root == m_root) {
        return;
    }
    m_saved[static_cast<int>(m_root)] = {m_frames, m_providerAuto, true};
    m_root = root;
    emit rootChanged();
    m_filter.clear();
    const SavedPosition& saved = m_saved[static_cast<int>(root)];
    if (saved.valid) {
        m_frames = saved.frames;
        m_providerAuto = saved.providerAuto;
    } else if (root == Root::Tools) {
        resetToolsFrames();
    } else {
        m_frames.clear();
        m_providerAuto = false;
    }
    if (root == Root::Sources && !m_frames.isEmpty() && !sourceExists(m_frames.first().key)) {
        // the drive it was on has been unplugged meanwhile
        m_frames.clear();
        m_providerAuto = false;
    }
    showCurrent();
}

void BrowseNavigator::showTool(const QString& key) {
    if (!m_pTools) {
        return;
    }
    if (m_root != Root::Tools) {
        m_saved[static_cast<int>(m_root)] = {m_frames, m_providerAuto, true};
        m_root = Root::Tools;
        emit rootChanged();
    }
    m_filter.clear();
    resetToolsFrames();
    rebuild();
    for (int i = 0; i < m_shown.size(); ++i) {
        if (m_shown.at(i).key == key) {
            open(i);
            return;
        }
    }
    emit showListPage();
}

bool BrowseNavigator::atTracks() const {
    return !m_frames.isEmpty() && m_frames.last().kind == Kind::Leaf;
}

QList<BrowseNavProvider*> BrowseNavigator::providersFor(const QString& source) const {
    QList<BrowseNavProvider*> result;
    if (source == kToolsSource) {
        if (m_pTools) {
            result.append(m_pTools);
        }
        return result;
    }
    for (BrowseNavProvider* pProvider : m_providers) {
        const QList<BrowseNavEntry> sources = pProvider->navSources();
        for (const BrowseNavEntry& entry : sources) {
            if (entry.key == source) {
                result.append(pProvider);
                break;
            }
        }
    }
    // The plain folders of a drive are only its way in when it has no library of its own
    bool hasLibrary = false;
    for (const BrowseNavProvider* pProvider : std::as_const(result)) {
        hasLibrary = hasLibrary || !pProvider->navFallback();
    }
    if (hasLibrary) {
        result.removeIf([](const BrowseNavProvider* pProvider) { return pProvider->navFallback(); });
    }
    return result;
}

bool BrowseNavigator::hasNonFallbackSource(const QString& key) const {
    for (BrowseNavProvider* pProvider : m_providers) {
        if (pProvider->navFallback()) {
            continue;
        }
        const QList<BrowseNavEntry> sources = pProvider->navSources();
        for (const BrowseNavEntry& entry : sources) {
            if (entry.key == key) {
                return true;
            }
        }
    }
    return false;
}

void BrowseNavigator::triggerAction(const QString& key) {
    if (key == kRefreshKey) {
        emit refreshDrivesRequested();
    }
}

BrowseNavProvider* BrowseNavigator::providerNamed(const QString& name) const {
    if (m_pTools && m_pTools->navName() == name) {
        return m_pTools;
    }
    for (BrowseNavProvider* pProvider : m_providers) {
        if (pProvider->navName() == name) {
            return pProvider;
        }
    }
    return nullptr;
}

QString BrowseNavigator::currentSource() const {
    return m_frames.isEmpty() ? QString() : m_frames.first().key;
}

BrowseNavProvider* BrowseNavigator::currentProvider() const {
    for (const Frame& frame : m_frames) {
        if (frame.kind == Kind::Provider) {
            return providerNamed(frame.key);
        }
    }
    return nullptr;
}

QStringList BrowseNavigator::currentSub() const {
    QStringList sub;
    for (const Frame& frame : m_frames) {
        if (frame.kind == Kind::Sub || frame.kind == Kind::Leaf) {
            sub.append(frame.key);
        }
    }
    return sub;
}

bool BrowseNavigator::sourceExists(const QString& source) const {
    return !providersFor(source).isEmpty();
}

void BrowseNavigator::pushProviderIfSingle() {
    m_providerAuto = false;
    if (m_frames.size() != 1 || m_frames.first().kind != Kind::Source) {
        return;
    }
    const QList<BrowseNavProvider*> providers = providersFor(m_frames.first().key);
    if (providers.size() == 1) {
        // Only one database on this drive: no need to ask which
        m_providerAuto = true;
        m_frames.append({Kind::Provider, providers.first()->navName(), providers.first()->navName()});
    }
}

bool BrowseNavigator::searchable() const {
    // More rows than a page of them shows: the sources and database choices and the category page are shorter
    constexpr int kMinRowsForSearch = 8;
    return !m_loading && !m_frames.isEmpty() && m_frames.last().kind != Kind::Source &&
            m_frames.last().kind != Kind::Leaf && m_entries.size() > kMinRowsForSearch;
}

void BrowseNavigator::applyFilter() {
    m_shown.clear();
    const QStringList words = m_filter.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const BrowseNavEntry& entry : std::as_const(m_entries)) {
        bool matches = true;
        for (const QString& word : words) {
            if (!entry.label.contains(word, Qt::CaseInsensitive)) {
                matches = false;
                break;
            }
        }
        if (matches) {
            m_shown.append(entry);
        }
    }
}

void BrowseNavigator::setFilter(const QString& text) {
    const QString trimmed = text.trimmed();
    if (trimmed == m_filter) {
        return;
    }
    m_filter = trimmed;
    applyFilter();
    emit changed();
}

void BrowseNavigator::rebuild() {
    m_entries.clear();
    m_loading = false;

    if (m_frames.isEmpty()) {
        // The sources, in two parts: the drives that are plugged in (each listed once, even with two databases on it), and
        // the Computer (Local Media)
        QList<BrowseNavEntry> drives;
        QList<BrowseNavEntry> local;
        for (BrowseNavProvider* pProvider : std::as_const(m_providers)) {
            const QList<BrowseNavEntry> sources = pProvider->navSources();
            for (const BrowseNavEntry& source : sources) {
                if (pProvider->navFallback() && hasNonFallbackSource(source.key)) {
                    continue; // a drive with its own library is listed by that library
                }
                QList<BrowseNavEntry>& target = source.section == QLatin1String("local") ? local : drives;
                bool merged = false;
                for (BrowseNavEntry& existing : target) {
                    if (existing.key == source.key) {
                        existing.detail += QStringLiteral(" · ") + pProvider->navName();
                        if (existing.ejectPath.isEmpty()) {
                            existing.ejectPath = source.ejectPath;
                        }
                        merged = true;
                        break;
                    }
                }
                if (!merged) {
                    BrowseNavEntry entry = source;
                    if (entry.detail.isEmpty() && !pProvider->navHidesStep()) {
                        entry.detail = pProvider->navName(); // "Rekordbox": which database it is
                    }
                    entry.leaf = false;
                    if (entry.icon.isEmpty()) {
                        entry.icon = QStringLiteral("usb");
                    }
                    target.append(entry);
                }
            }
        }

        // (the Refresh button is the old start pages' "Not seeing your drive?")
        BrowseNavEntry drivesHeader;
        drivesHeader.header = true;
        drivesHeader.label = tr("External Drives");
        drivesHeader.actionLabel = tr("Refresh");
        drivesHeader.actionKey = kRefreshKey;
        m_entries.append(drivesHeader);
        if (drives.isEmpty()) {
            BrowseNavEntry none;
            none.placeholder = true;
            none.label = tr("None found");
            m_entries.append(none);
        } else {
            m_entries += drives;
        }
        if (!local.isEmpty()) {
            BrowseNavEntry localHeader;
            localHeader.header = true;
            localHeader.label = tr("Local Media");
            m_entries.append(localHeader);
            m_entries += local;
        }
    } else if (m_frames.last().kind == Kind::Source) {
        // The drive has several databases: which one?
        for (BrowseNavProvider* pProvider : providersFor(m_frames.first().key)) {
            BrowseNavEntry entry;
            entry.label = pProvider->navName();
            entry.key = pProvider->navName();
            entry.icon = pProvider->navName().toLower(); // "rekordbox", "serato"
            m_entries.append(entry);
        }
    } else if (m_frames.last().kind != Kind::Leaf) {
        BrowseNavProvider* pProvider = currentProvider();
        if (pProvider) {
            const QString source = currentSource();
            if (pProvider->navNeedsPrepare(source)) {
                m_loading = true;
                pProvider->navPrepare(source);
            } else {
                m_entries = pProvider->navChildren(source, currentSub());
            }
        }
    }
    applyFilter();
    emit changed();
}

void BrowseNavigator::open(int index) {
    if (m_loading || index < 0 || index >= m_shown.size()) {
        return;
    }
    const BrowseNavEntry entry = m_shown.at(index);
    if (entry.header || entry.placeholder) {
        return; // a heading and a "None found" are not rows to open
    }
    m_filter.clear(); // a new page starts unfiltered
    if (m_frames.isEmpty()) {
        m_frames.append({Kind::Source, entry.key, entry.label});
        pushProviderIfSingle();
        rebuild();
        emit showListPage();
    } else if (m_frames.last().kind == Kind::Source) {
        m_frames.append({Kind::Provider, entry.key, entry.label});
        rebuild();
        emit showListPage();
    } else if (entry.leaf) {
        BrowseNavProvider* pProvider = currentProvider();
        m_frames.append({Kind::Leaf, entry.key, entry.label});
        if (pProvider) {
            // The provider puts its track list on screen
            pProvider->navOpen(currentSource(), currentSub(), entry.label);
        }
        emit changed();
    } else {
        m_frames.append({Kind::Sub, entry.key, entry.label});
        rebuild();
        emit showListPage();
    }
}

void BrowseNavigator::goToDepth(int depth) {
    m_filter.clear();
    // (the Tools' first two frames are their root: there is nothing above them)
    depth = std::max(depth, m_root == Root::Tools ? 2 : 0);
    if (depth < m_frames.size()) {
        m_frames.resize(depth);
        if (depth == 1) {
            pushProviderIfSingle();
        }
    }
    rebuild();
    emit showListPage();
}

void BrowseNavigator::goBack() {
    if (!canGoBack()) {
        return;
    }
    // With the database step skipped, one step back from the categories is the sources
    if (m_frames.size() == 2 && m_providerAuto && m_root == Root::Sources) {
        goToDepth(0);
    } else {
        goToDepth(m_frames.size() - 1);
    }
}

void BrowseNavigator::showCurrent() {
    if (atTracks()) {
        if (m_leafShown && !m_leafShown()) {
            // Something else was on screen meanwhile (a Features page): bring the list back
            BrowseNavProvider* pProvider = currentProvider();
            if (pProvider) {
                pProvider->navOpen(currentSource(), currentSub(), m_frames.last().label);
            }
        }
        return;
    }
    m_filter.clear();
    rebuild();
    emit showListPage();
}

void BrowseNavigator::providerChanged() {
    if (!m_frames.isEmpty() && !sourceExists(m_frames.first().key)) {
        // The drive was unplugged
        m_filter.clear();
        m_frames.clear();
        m_providerAuto = false;
        rebuild();
        emit showListPage();
        return;
    }
    if (atTracks()) {
        emit changed();
    } else {
        rebuild();
    }
}
