#pragma once

#include <QWidget>

#include "widget/wbasewidget.h"

class BrowseNavigator;
class QHBoxLayout;
class QPushButton;

/// The strip at the top of Browse: a BACK button and the way taken so far ("Sources > DJ-STICK > Rekordbox > Artists > ..."),
/// each step tappable to jump back to it.
class WBrowseCrumbs : public QWidget, public WBaseWidget {
    Q_OBJECT
  public:
    WBrowseCrumbs(QWidget* pParent, BrowseNavigator* pNavigator);

  protected:
    void showEvent(QShowEvent* pEvent) override;
    void resizeEvent(QResizeEvent* pEvent) override;

  private slots:
    void rebuild();

  private:
    BrowseNavigator* m_pNavigator;
    QPushButton* m_pBack;
    QWidget* m_pTrail;
    QHBoxLayout* m_pTrailLayout;
};
