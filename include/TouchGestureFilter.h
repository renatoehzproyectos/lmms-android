/*
 * TouchGestureFilter.h - EXPERIMENTAL two-finger pan / pinch zoom for LMMS editors
 *
 * Part of the LMMS Android port. Licensed under the GNU GPL v2 or later, like LMMS.
 * STATUS: untested. Off by default (see android::installTouchSupport()).
 *
 * Qt only delivers TouchUpdate events to a widget that accepted TouchBegin, and a widget that
 * accepts touches no longer gets synthesized mouse events. This filter therefore accepts touches on the
 * editor widgets and re-creates mouse events itself for single-finger input, while two fingers
 * are translated into the wheel events LMMS editors already understand (scroll, Shift = horizontal,
 * Ctrl = zoom).
 */
#ifndef LMMS_GUI_TOUCH_GESTURE_FILTER_H
#define LMMS_GUI_TOUCH_GESTURE_FILTER_H

#include "lmmsconfig.h"

#ifdef LMMS_BUILD_ANDROID

#include <QObject>
#include <QPointF>
#include <QPointer>

class QWidget;

namespace lmms::gui
{

class TouchGestureFilter : public QObject
{
public:
	explicit TouchGestureFilter(QObject* parent = nullptr) : QObject(parent) {}

protected:
	bool eventFilter(QObject* watched, QEvent* event) override;

private:
	static bool isEditor(const QObject* o);
	void sendMouse(int type, const QPointF& globalPos);

	QPointer<QWidget> m_pressTarget;
	bool m_singleDown = false;
	bool m_gesture = false;
	QPointF m_lastCentroid;
	double m_lastDistance = 0.0;
	QPointF m_panAccum;
	double m_pinchAccum = 0.0;
};

} // namespace lmms::gui

#endif // LMMS_BUILD_ANDROID
#endif // LMMS_GUI_TOUCH_GESTURE_FILTER_H
