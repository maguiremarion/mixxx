#pragma once

#include <QPoint>
#include <QWidget>

#include "library/libraryview.h"

class BrowseNavigator;
class QLabel;
class QListWidget;

/// The page of the Browse navigation that lists the current step's rows (sources, databases, categories, artists...) as big
/// finger-sized rows. Tapping a row goes one step further down.
class DlgBrowseNav : public QWidget, public LibraryView {
    Q_OBJECT
  public:
    DlgBrowseNav(QWidget* pParent, BrowseNavigator* pNavigator);

    void onShow() override;
    /// What is typed in the library's search box narrows the rows
    void onSearch(const QString& text) override;
    bool eventFilter(QObject* pObj, QEvent* pEvent) override;
    bool hasFocus() const override;
    void setFocus() override;

  protected:
    void resizeEvent(QResizeEvent* pEvent) override;
    void showEvent(QShowEvent* pEvent) override;

  private slots:
    void rebuild();

  private:
    void updateRowHeight();
    void updateSearchLine();

  private:
    BrowseNavigator* m_pNavigator;
    QListWidget* m_pList;
    QLabel* m_pMessage;
    QPoint m_lastTouch;
    bool m_searchLineShown = false; // the line under the search bar (only when the search bar is there)
};
