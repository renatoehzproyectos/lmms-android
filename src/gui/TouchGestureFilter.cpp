/*
 * TouchGestureFilter.cpp - EXPERIMENTAL two-finger pan / pinch zoom for LMMS editors
 * STATUS: untested. Qt6 API only.
 */
#include "TouchGestureFilter.h"

#ifdef LMMS_BUILD_ANDROID

#include <QApplication>
#include <QEvent>
#include <QMouseEvent>
#include <QTouchEvent>
#include <QWheelEvent>
#include <QWidget>
#include <cmath>

namespace lmms::gui
{

namespace
{
const char* const EditorClassNames[] = {
	"lmms::gui::PianoRoll", "lmms::gui::AutomationEditor", "lmms::gui::SongEditor",
};
} // namespace

bool TouchGestureFilter::isEditor(const QObject* o)
{
	for (const char* name : EditorClassNames)
	{
		if (o->metaObject()->className() == QByteArray(name)) { return true; }
	}
	return false;
}

void TouchGestureFilter::sendMouse(int type, const QPointF& globalPos)
{
	QWidget* target = m_pressTarget;
	if (type == QEvent::MouseButtonPress)
	{
		target = QApplication::widgetAt(globalPos.toPoint());
		m_pressTarget = target;
	}
	if (!target) { return; }

	const auto evType = static_cast<QEvent::Type>(type);
	const auto buttons = type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton;
	QMouseEvent ev(evType, target->mapFromGlobal(globalPos.toPoint()), globalPos, Qt::LeftButton, buttons, Qt::NoModifier);
	QCoreApplication::sendEvent(target, &ev);
}

bool TouchGestureFilter::eventFilter(QObject* watched, QEvent* event)
{
	switch (event->type())
	{
	case QEvent::Show:
		// Opt the editors in to touch events (leaves every other widget on Qt's default behaviour)
		if (auto* w = qobject_cast<QWidget*>(watched); w && isEditor(w) && !w->testAttribute(Qt::WA_AcceptTouchEvents))
		{
			w->setAttribute(Qt::WA_AcceptTouchEvents);
		}
		return false;

	case QEvent::TouchBegin:
	case QEvent::TouchUpdate:
	case QEvent::TouchEnd:
	case QEvent::TouchCancel:
		break;
	default:
		return false;
	}

	auto* widget = qobject_cast<QWidget*>(watched);
	if (!widget || !isEditor(widget)) { return false; }

	auto* te = static_cast<QTouchEvent*>(event);
	const auto& points = te->points();
	const bool ending = event->type() == QEvent::TouchEnd || event->type() == QEvent::TouchCancel;
	te->accept();

	if (points.size() >= 2 && !ending)
	{
		const QPointF a = points[0].position();
		const QPointF b = points[1].position();
		const QPointF centroid = (a + b) / 2.0;
		const double distance = std::hypot(a.x() - b.x(), a.y() - b.y());

		if (m_singleDown)
		{
			// Second finger arrived: end the single-finger mouse interaction
			sendMouse(QEvent::MouseButtonRelease, points[0].globalPosition());
			m_singleDown = false;
		}

		if (m_gesture)
		{
			m_panAccum += centroid - m_lastCentroid;
			if (m_lastDistance > 1.0) { m_pinchAccum += distance - m_lastDistance; }

			const QPointF global = (points[0].globalPosition() + points[1].globalPosition()) / 2.0;
			auto wheel = [&](QPoint angle, Qt::KeyboardModifiers mods) {
				QWheelEvent we(centroid, global, QPoint(), angle, Qt::NoButton, mods, Qt::NoScrollPhase, false);
				QCoreApplication::sendEvent(widget, &we);
			};

			constexpr double panStep = 24.0;   // pixels of finger travel per wheel notch
			constexpr double pinchStep = 40.0; // pixels of finger spread per zoom notch
			while (std::abs(m_panAccum.y()) >= panStep)
			{
				const int dir = m_panAccum.y() > 0 ? 1 : -1;
				wheel(QPoint(0, dir * 120), Qt::NoModifier);
				m_panAccum.ry() -= dir * panStep;
			}
			while (std::abs(m_panAccum.x()) >= panStep)
			{
				const int dir = m_panAccum.x() > 0 ? 1 : -1;
				wheel(QPoint(0, dir * 120), Qt::ShiftModifier);
				m_panAccum.rx() -= dir * panStep;
			}
			while (std::abs(m_pinchAccum) >= pinchStep)
			{
				const int dir = m_pinchAccum > 0 ? 1 : -1;
				wheel(QPoint(0, dir * 120), Qt::ControlModifier);
				m_pinchAccum -= dir * pinchStep;
			}
		}
		else
		{
			m_gesture = true;
			m_panAccum = QPointF();
			m_pinchAccum = 0.0;
		}
		m_lastCentroid = centroid;
		m_lastDistance = distance;
		return true;
	}

	// Single finger (or finger lifted): behave like a left mouse button
	if (m_gesture)
	{
		if (ending || points.size() < 2) { m_gesture = false; }
		return true; // swallow the remainder of the gesture, no stray clicks
	}

	if (points.isEmpty()) { return true; }
	const QPointF global = points[0].globalPosition();
	switch (event->type())
	{
	case QEvent::TouchBegin:
		m_singleDown = true;
		sendMouse(QEvent::MouseButtonPress, global);
		break;
	case QEvent::TouchUpdate:
		if (m_singleDown) { sendMouse(QEvent::MouseMove, global); }
		break;
	default:
		if (m_singleDown) { sendMouse(QEvent::MouseButtonRelease, global); }
		m_singleDown = false;
		break;
	}
	return true;
}

} // namespace lmms::gui

#endif // LMMS_BUILD_ANDROID
