#pragma once

#include <QPoint>
#include <QString>

class QWidget;

namespace browsenav {

/// Ejects a drive the way the eject button in the classic list does: refuses while a deck has one of its tracks loaded
/// ("Drive in use by Deck 1"), otherwise unmounts and powers it off. What happens is said in a small notice at
/// `noticeAnchor` (in `pOwner`'s window).
void ejectDrive(QWidget* pOwner, const QString& drivePath, const QPoint& noticeAnchor);

} // namespace browsenav
