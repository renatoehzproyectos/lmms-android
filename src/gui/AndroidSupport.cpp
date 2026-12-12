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

QString homeDir() { return QString::fromLocal8Bit(qgetenv("HOME")); }

QByteArray readAll(const QString& path)
{
	QFile f(path);
	return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray{};
}

bool copyStream(QFile& src, QFile& dst)
{
	constexpr qint64 chunk = 1 << 20;
	while (!src.atEnd())
	{
		const QByteArray buf = src.read(chunk);
		if (buf.isEmpty() && !src.atEnd()) { return false; }
		if (dst.write(buf) != buf.size()) { return false; }
	}
	return true;
}

QString uniqueName(const QString& dir, const QString& name)
{
	if (!QFileInfo::exists(dir + "/" + name)) { return name; }
	const QFileInfo fi(name);
	for (int i = 1; i < 1000; ++i)
	{
		const QString candidate = fi.completeBaseName() + QString(" (%1)").arg(i)
			+ (fi.suffix().isEmpty() ? QString{} : "." + fi.suffix());
		if (!QFileInfo::exists(dir + "/" + candidate)) { return candidate; }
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
	// Without DontUseNativeDialog, Qt on Android shows the system picker (ACTION_OPEN_DOCUMENT)
	const QList<QUrl> urls = QFileDialog::getOpenFileUrls(parent, title, QUrl(), filter);
	if (urls.isEmpty()) { return imported; }

	QDir().mkpath(destDir);
	int failed = 0;
	int counter = 0;
	for (const QUrl& url : urls)
	{
		const QString source = url.isLocalFile() ? url.toLocalFile() : url.toString();
		QString name = QFileInfo(source).fileName();
		if (name.isEmpty()) { name = QString("imported-%1").arg(++counter); }
		name.replace('/', '_');
		name = uniqueName(destDir, name);

		QFile src(source);
		QFile dst(destDir + "/" + name);
		if (src.open(QIODevice::ReadOnly) && dst.open(QIODevice::WriteOnly) && copyStream(src, dst))
		{
			imported << dst.fileName();
		}
		else
		{
			dst.remove();
			++failed;
		}
	}

	if (failed > 0)
	{
		QMessageBox::warning(parent, title, QObject::tr("%1 file(s) could not be imported.").arg(failed));
	}
	return imported;
}

bool exportToDevice(QWidget* parent, const QString& localFile)
{
	const QString title = QObject::tr("Export to device");
	const QUrl target = QFileDialog::getSaveFileUrl(parent, title, QUrl(QFileInfo(localFile).fileName()));
	if (target.isEmpty()) { return false; }

	QFile src(localFile);
	QFile dst(target.isLocalFile() ? target.toLocalFile() : target.toString());
	if (src.open(QIODevice::ReadOnly) && dst.open(QIODevice::WriteOnly | QIODevice::Truncate) && copyStream(src, dst))
	{
		return true;
	}
	QMessageBox::warning(parent, title, QObject::tr("Could not write the file to the selected location."));
	return false;
}

} // namespace lmms::android

#endif // LMMS_BUILD_ANDROID
