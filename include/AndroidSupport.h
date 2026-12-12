/*
 * AndroidSupport.h - Android-specific startup, storage and SAF helpers
 *
 * Part of the LMMS Android port. Licensed under the GNU GPL v2 or later, like LMMS.
 * STATUS: untested (written without access to a compiler or a device).
 */
#ifndef LMMS_ANDROID_SUPPORT_H
#define LMMS_ANDROID_SUPPORT_H

#include "lmmsconfig.h"

#ifdef LMMS_BUILD_ANDROID

#include <QString>
#include <QStringList>

class QWidget;

namespace lmms::android
{

//! Call BEFORE the QApplication is constructed: sets the UI scale (QT_SCALE_FACTOR).
//! Default 0.75; override by putting a number (0.3 - 3.0) in <app files dir>/ui-scale.txt
//! or by setting QT_SCALE_FACTOR.
void prepareEnvironment();

//! Call AFTER the QApplication exists: extracts the bundled LMMS data (presets, samples,
//! themes, ...) from the APK assets to app storage (once per build) and points LMMS_DATA_DIR at it.
void initializeStorage();

//! Optional experimental touch gestures (two-finger pan / pinch zoom in the editors).
//! Enabled only when env LMMS_TOUCH_GESTURES=1 or <app files dir>/touch-gestures exists.
void installTouchSupport();

//! Opens the system document picker (Storage Access Framework) and copies the chosen
//! files into @p destDir. Returns the local paths of the copies.
QStringList importFromDevice(QWidget* parent, const QString& destDir, const QString& filter, const QString& title);

//! Lets the user pick a destination with the system "create document" picker (SAF)
//! and copies @p localFile there. Returns true on success.
bool exportToDevice(QWidget* parent, const QString& localFile);

} // namespace lmms::android

#endif // LMMS_BUILD_ANDROID
#endif // LMMS_ANDROID_SUPPORT_H
