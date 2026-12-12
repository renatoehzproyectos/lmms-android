/*
 * AndroidSupport.cpp - Android-specific startup, storage and SAF helpers
 *
 * Part of the LMMS Android port. Licensed under the GNU GPL v2 or later, like LMMS.
 * STATUS: untested (written without access to a compiler or a device).
 */
#include "AndroidSupport.h"

#ifdef LMMS_BUILD_ANDROID

#include <QApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QStandardPaths>
#include <QUrl>

#include "TouchGestureFilter.h"

namespace lmms::android
{

namespace
{

constexpr auto DataAssetRoot = "assets:/lmms-data";
constexpr auto StampName = "data-stamp.txt";

QString homeDir() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); }

QByteArray readAll(const QString& path)
{
	QFile f(path);
	if (!f.open(QIODevice::ReadOnly)) { return {}; }
	return f.readAll();
}

QString uniqueDest(const QString& dir, const QString& name)
{
	const QString candidate = dir + "/" + name;
	if (!QFileInfo::exists(candidate)) { return candidate; }
	const QFileInfo fi(name);
	for (int i = 1; i < 1000; ++i)
	{
		const QString candidate = dir + "/" + fi.completeBaseName() + QString("_%1.").arg(i) + fi.suffix();
		if (!QFileInfo::exists(candidate)) { return candidate; }
	}
	return name;
}

} // namespace

void prepareEnvironment()
{
	if (!qEnvironmentVariableIsSet("QT_SCALE_FACTOR"))
	{
		// Prefer 1.0: sub-1.0 scale factors worsen dialog touch hit-testing on Qt 6.8 Android.
		double scale = 1.0;
		bool ok = false;
		const double v = readAll(homeDir() + "/ui-scale.txt").trimmed().toDouble(&ok);
		if (ok && v >= 0.3 && v <= 3.0) { scale = v; }
		qputenv("QT_SCALE_FACTOR", QByteArray::number(scale));
	}
	if (!qEnvironmentVariableIsSet("QT_SCALE_FACTOR_ROUNDING_POLICY"))
	{
		qputenv("QT_SCALE_FACTOR_ROUNDING_POLICY", "PassThrough");
	}
}

void initializeStorage()
{
	const QString dataRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/lmms-data";
	const QByteArray assetStamp = readAll(QString("%1/%2").arg(DataAssetRoot, StampName));
	const QByteArray haveStamp = readAll(dataRoot + "/" + StampName);

	if (assetStamp.isEmpty())
	{
		qWarning("Android: no bundled LMMS data found in APK assets (%s); presets/samples will be missing", DataAssetRoot);
	}
	else if (assetStamp != haveStamp)
	{
		qInfo("Android: extracting LMMS data to %s", qPrintable(dataRoot));
		QDir(dataRoot).removeRecursively();
		QDir().mkpath(dataRoot);

		int failures = 0;
		const int prefix = QString(DataAssetRoot).size();
		QDirIterator it(DataAssetRoot, QDir::AllEntries | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
		while (it.hasNext())
		{
			const QString src = it.next();
			const QString dst = dataRoot + src.mid(prefix);
			if (it.fileInfo().isDir()) { QDir().mkpath(dst); continue; }
			QDir().mkpath(QFileInfo(dst).absolutePath());
			if (!QFile::copy(src, dst)) { ++failures; continue; }
			QFile::setPermissions(dst, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
		}
		if (failures > 0) { qWarning("Android: %d data files failed to extract", failures); }
		else
		{
			// Written last so an interrupted extraction is retried on the next launch
			QFile stamp(dataRoot + "/" + StampName);
			if (stamp.open(QIODevice::WriteOnly)) { stamp.write(assetStamp); }
		}
	}

	qputenv("LMMS_DATA_DIR", dataRoot.toLocal8Bit());
}

void installTouchSupport()
{
	const bool enabled = qEnvironmentVariableIntValue("LMMS_TOUCH_GESTURES") == 1
		|| QFileInfo::exists(homeDir() + "/touch-gestures");
	if (!enabled) { return; }
	qApp->installEventFilter(new gui::TouchGestureFilter(qApp));
}

QStringList importFromDevice(QWidget* parent, const QString& destDir, const QString& filter, const QString& title)
{
	QStringList imported;
	// Without DontUseNativeDialog, Qt on Android shows the system picker (ACTION_OPEN_DOCUMENT).
	QFileDialog dlg(parent, title);
	dlg.setFileMode(QFileDialog::ExistingFiles);
	dlg.setNameFilter(filter);
	dlg.setOption(QFileDialog::DontUseNativeDialog, false);
	if (dlg.exec() != QDialog::Accepted) { return imported; }

	QDir().mkpath(destDir);
	for (const QString& src : dlg.selectedFiles())
	{
		const QString name = QFileInfo(src).fileName();
		const QString dst = uniqueDest(destDir, name);
		if (QFile::copy(src, dst))
		{
			QFile::setPermissions(dst, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
			imported << dst;
		}
	}
	return imported;
}

bool exportToDevice(QWidget* parent, const QString& localFile)
{
	const QString suggested = QFileInfo(localFile).fileName();
	QFileDialog dlg(parent, QObject::tr("Export"));
	dlg.setAcceptMode(QFileDialog::AcceptSave);
	dlg.setFileMode(QFileDialog::AnyFile);
	dlg.selectFile(suggested);
	dlg.setOption(QFileDialog::DontUseNativeDialog, false);
	if (dlg.exec() != QDialog::Accepted || dlg.selectedFiles().isEmpty()) { return false; }
	const QString dest = dlg.selectedFiles().first();
	QFile::remove(dest);
	return QFile::copy(localFile, dest);
}

} // namespace lmms::android

#endif // LMMS_BUILD_ANDROID
