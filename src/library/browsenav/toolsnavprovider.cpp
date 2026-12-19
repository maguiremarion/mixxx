#include "library/browsenav/toolsnavprovider.h"

#include <QCoreApplication>

#include "library/autodj/autodjfeature.h"
#include "library/recording/recordingfeature.h"
#include "library/trackset/setlogfeature.h"
#include "library/treeitem.h"
#include "library/treeitemmodel.h"

namespace {
const QString kAutoDj = QStringLiteral("autodj");
const QString kHistory = QStringLiteral("history");
const QString kRecordings = QStringLiteral("recordings");

QString t(const char* text) {
    return QCoreApplication::translate("ToolsNavProvider", text);
}
} // namespace

ToolsNavProvider::ToolsNavProvider(
        AutoDJFeature* pAutoDJ, SetlogFeature* pHistory, RecordingFeature* pRecordings)
        : m_pAutoDJ(pAutoDJ),
          m_pHistory(pHistory),
          m_pRecordings(pRecordings) {
}

QList<BrowseNavEntry> ToolsNavProvider::navChildren(const QString& source, const QStringList& sub) {
    Q_UNUSED(source);
    QList<BrowseNavEntry> entries;
    if (sub.isEmpty()) {
        BrowseNavEntry autoDj;
        autoDj.label = t("Auto DJ");
        autoDj.key = kAutoDj;
        autoDj.leaf = true;
        autoDj.icon = QStringLiteral("autodj");
        entries.append(autoDj);

        BrowseNavEntry history;
        history.label = t("History");
        history.key = kHistory;
        history.leaf = false;
        history.icon = QStringLiteral("history");
        entries.append(history);

        BrowseNavEntry recordings;
        recordings.label = t("Recordings");
        recordings.key = kRecordings;
        recordings.leaf = true;
        recordings.icon = QStringLiteral("recordings");
        entries.append(recordings);
    } else if (sub.first() == kHistory && m_pHistory) {
        // ALL, then one row per day that has played tracks (the same list the sidebar showed under History)
        m_pHistory->refreshHistoryDays();
        TreeItemModel* pModel = m_pHistory->sidebarModel();
        TreeItem* pRoot = pModel ? pModel->getRootItem() : nullptr;
        for (int row = 0; pRoot && row < pRoot->childRows(); ++row) {
            BrowseNavEntry entry;
            entry.label = pRoot->child(row)->getLabel();
            entry.key = QString::number(row);
            entry.leaf = true;
            entry.icon = row == 0 ? QStringLiteral("all") : QStringLiteral("history");
            entries.append(entry);
        }
    }
    return entries;
}

void ToolsNavProvider::navOpen(const QString& source, const QStringList& sub, const QString& label) {
    Q_UNUSED(source);
    if (sub.isEmpty()) {
        return;
    }
    const QString& tool = sub.first();
    if (tool == kAutoDj) {
        if (m_pAutoDJ) {
            m_pAutoDJ->activate();
        }
    } else if (tool == kRecordings) {
        if (m_pRecordings) {
            m_pRecordings->activate();
        }
    } else if (tool == kHistory && sub.size() >= 2 && m_pHistory) {
        TreeItemModel* pModel = m_pHistory->sidebarModel();
        TreeItem* pRoot = pModel ? pModel->getRootItem() : nullptr;
        if (!pRoot) {
            return;
        }
        // By the name it was listed under; by its place if the days changed meanwhile and the name is gone
        int row = sub.at(1).toInt();
        for (int i = 0; i < pRoot->childRows(); ++i) {
            if (pRoot->child(i)->getLabel() == label) {
                row = i;
                break;
            }
        }
        if (row >= 0 && row < pRoot->childRows()) {
            m_pHistory->activateChild(pModel->index(row, 0));
        }
    }
}
