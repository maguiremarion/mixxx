#pragma once

#include <QHash>
#include <QString>
#include <QThread>
#include <QThreadPool>
#include <functional>

/// Background workers for the lookups a table makes for its rows (a waveform file read off a USB drive, a cover pulled out of
/// an audio file). The request made LAST runs first.
///
/// Why: a table asks for a row's data when the row is first drawn. In a fast scroll hundreds of rows are drawn for a moment
/// each; a first-in first-out queue would read all of them, in order, before it got to the rows the table finally stopped
/// at, so those would show up long after the scroll ended. Newest first, the rows on screen go first and the ones that
/// scrolled past are read afterwards, when there is nothing better to do (or never, if the user keeps scrolling).
///
/// A row that is asked for again while its request is still waiting far back (more than kBuriedAfter requests ago) is
/// queued again at the front; the old request still runs and its result is the same. GUI thread only, except the queued
/// functions themselves.
class NewestFirstQueue {
  public:
    explicit NewestFirstQueue(int threads) {
        m_pool.setMaxThreadCount(threads);
        // lookups read files off the USB stick and leave the CPU to the interface (and the decks' waveforms)
        m_pool.setThreadPriority(QThread::LowPriority);
    }

    /// True while a request for `key` has been made and its result has not come back yet.
    bool isQueued(const QString& key) const {
        return m_queuedAt.contains(key);
    }
    /// True when the request for `key` has so many newer ones in front of it that it would wait a long time.
    bool isBuried(const QString& key) const {
        const auto it = m_queuedAt.constFind(key);
        return it != m_queuedAt.constEnd() && m_counter - it.value() > kBuriedAfter;
    }
    /// Queues `work` (it runs on a worker thread) ahead of everything queued before it.
    void queue(const QString& key, std::function<void()> work) {
        m_queuedAt.insert(key, ++m_counter);
        m_pool.start(std::move(work), m_counter);
    }
    /// Call when the result for `key` has come back (on the GUI thread).
    void done(const QString& key) {
        m_queuedAt.remove(key);
    }

  private:
    // Well over what is on screen at once (a dozen rows), so the rows of one screenful never count as buried by each other
    static constexpr int kBuriedAfter = 40;
    QThreadPool m_pool;
    QHash<QString, int> m_queuedAt;
    int m_counter = 0;
};
