#pragma once

#include <QFrame>
#include <QTimer>

class QLabel;

/// A small notice in the top right corner of the main window: an (i) and what happened. It goes away by itself after a
/// few seconds, or at once when it is tapped. It takes no focus and covers little, so it does not get in the way the
/// way a dialog with an OK button does.
///
/// It is a window of its own (a tool tip window, like the other pop-ups): the big waveforms are native windows that
/// draw over anything placed on the main window.
class WToastNotice : public QFrame {
    Q_OBJECT
  public:
    explicit WToastNotice(QWidget* pMainWindow);

    /// `title` is plain text, `detailsHtml` the lines below it (<br> between them). Replaces a notice that is still up.
    void showNotice(const QString& title, const QString& detailsHtml, int timeoutMs = 6000);

  protected:
    void mousePressEvent(QMouseEvent* pEvent) override;

  private:
    void placeInCorner();

    QWidget* m_pMainWindow;
    QLabel* m_pText;
    QTimer m_hideTimer;
};
