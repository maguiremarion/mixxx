#include "library/browsenav/driveeject.h"

#include <QChar>
#include <QPointer>
#include <QProcess>
#include <QRegularExpression>
#include <QWidget>

#include "library/volumewatcher.h"
#include "mixer/playerinfo.h"
#include "track/track.h"
#include "widget/wnotice.h"

namespace browsenav {

namespace {
#ifndef Q_OS_MACOS
// "/dev/sda1" -> "/dev/sda", "/dev/mmcblk0p1" -> "/dev/mmcblk0"
QString wholeDiskDevice(const QString& partition) {
    static const QRegularExpression kPartitioned(
            QStringLiteral("^(/dev/(?:nvme\\d+n\\d+|mmcblk\\d+))p\\d+$"));
    static const QRegularExpression kNumbered(QStringLiteral("^(/dev/[a-z]+)\\d+$"));
    auto match = kPartitioned.match(partition);
    if (match.hasMatch()) {
        return match.captured(1);
    }
    match = kNumbered.match(partition);
    return match.hasMatch() ? match.captured(1) : partition;
}
#endif
} // namespace

void ejectDrive(QWidget* pOwner, const QString& drivePath, const QPoint& noticeAnchor) {
    QPointer<QWidget> guard(pOwner);
    const auto say = [guard, noticeAnchor](const QString& text) {
        if (guard) {
            WNotice::show(guard->window(), text, noticeAnchor);
        }
    };

    // Never pull a drive out from under a loaded track.
    const QString prefix = drivePath.endsWith(QChar('/')) ? drivePath : drivePath + QChar('/');
    PlayerInfo& playerInfo = PlayerInfo::instance();
    QStringList busyDecks;
    for (int deck = 1; deck <= playerInfo.numDecks(); ++deck) {
        const TrackPointer pTrack = playerInfo.getTrackInfo(QStringLiteral("[Channel%1]").arg(deck));
        if (pTrack && pTrack->getLocation().startsWith(prefix)) {
            busyDecks << QString::number(deck);
        }
    }
    if (!busyDecks.isEmpty()) {
        say(QObject::tr("Drive in use by Deck %1").arg(busyDecks.join(QStringLiteral(" & "))) + QChar('\n') +
                QObject::tr("Eject the track from the deck first."));
        return;
    }

    QString device;
    for (const VolumeWatcher::Volume& volume : VolumeWatcher::externalVolumes()) {
        if (volume.rootPath == drivePath) {
            device = volume.device;
            break;
        }
    }

    say(QObject::tr("Ejecting..."));
    auto* pProcess = new QProcess(pOwner);
    QObject::connect(pProcess,
            &QProcess::finished,
            pProcess,
            [say, pProcess](int exitCode, QProcess::ExitStatus status) {
                if (status != QProcess::NormalExit || exitCode != 0) {
                    say(QObject::tr("Drive is busy") + QChar('\n') +
                            QObject::tr("Close anything using it, then try again."));
                }
                // On success the drive disappears and the lists update by themselves.
                pProcess->deleteLater();
            });
    QObject::connect(pProcess,
            &QProcess::errorOccurred,
            pProcess,
            [say, pProcess](QProcess::ProcessError error) {
                if (error == QProcess::FailedToStart) {
                    say(QObject::tr("Can't eject"));
                    pProcess->deleteLater();
                }
            });
#if defined(Q_OS_MACOS)
    Q_UNUSED(device);
    pProcess->start(QStringLiteral("/bin/sh"),
            {QStringLiteral("-c"),
                    QStringLiteral("/usr/sbin/diskutil eject \"$1\" || "
                                   "/usr/sbin/diskutil unmount \"$1\""),
                    QStringLiteral("sh"),
                    drivePath});
#else
    pProcess->start(QStringLiteral("/bin/sh"),
            {QStringLiteral("-c"),
                    QStringLiteral("udisksctl unmount -b \"$1\" && "
                                   "{ udisksctl power-off -b \"$2\" || true; }"),
                    QStringLiteral("sh"),
                    device,
                    wholeDiskDevice(device)});
#endif
}

} // namespace browsenav
