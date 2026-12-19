#pragma once

#include "library/browsenav/browsenavigator.h"

class AutoDJFeature;
class SetlogFeature;
class RecordingFeature;

/// The Tools page of the Browse navigation: what you do with the music, not where it is. Auto DJ and Recordings open
/// their page; History lists "ALL" and the days played, each of which opens its track list. They are the same features
/// the old sidebar had, opened the same way.
class ToolsNavProvider : public BrowseNavProvider {
  public:
    ToolsNavProvider(AutoDJFeature* pAutoDJ, SetlogFeature* pHistory, RecordingFeature* pRecordings);

    QString navName() const override {
        return QStringLiteral("Tools");
    }
    QList<BrowseNavEntry> navSources() override {
        return {}; // not a drive: the navigator reaches the Tools through its own root
    }
    bool navNeedsPrepare(const QString&) override {
        return false;
    }
    void navPrepare(const QString&) override {
    }
    QList<BrowseNavEntry> navChildren(const QString& source, const QStringList& sub) override;
    void navOpen(const QString& source, const QStringList& sub, const QString& label) override;
    bool navHidesStep() const override {
        return true;
    }

  private:
    AutoDJFeature* m_pAutoDJ;
    SetlogFeature* m_pHistory;
    RecordingFeature* m_pRecordings;
};
