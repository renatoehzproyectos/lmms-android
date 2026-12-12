/*
 * AudioOboe.h - Android low-latency audio output via Google Oboe (AAudio/OpenSL ES)
 *
 * Part of the LMMS Android port. Licensed under the GNU GPL v2 or later, like LMMS.
 * STATUS: untested (written without access to a compiler or a device).
 */

#ifndef LMMS_AUDIO_OBOE_H
#define LMMS_AUDIO_OBOE_H

#include "lmmsconfig.h"

#ifdef LMMS_HAVE_OBOE

#include <atomic>
#include <memory>
#include <mutex>
#include <oboe/Oboe.h>

#include "AudioDevice.h"
#include "AudioDeviceSetupWidget.h"

namespace lmms
{

class AudioOboe : public AudioDevice, private oboe::AudioStreamDataCallback, private oboe::AudioStreamErrorCallback
{
public:
	AudioOboe(bool& successful, AudioEngine* audioEngine);
	~AudioOboe() override;

	static QString name() { return QT_TRANSLATE_NOOP("AudioDeviceSetupWidget", "Oboe (Android low-latency)"); }

	class setupWidget : public gui::AudioDeviceSetupWidget
	{
	public:
		setupWidget(QWidget* parent);
		~setupWidget() override = default;
		void saveSettings() override {}
	};

private:
	void startProcessingImpl() override;
	void stopProcessingImpl() override;

	bool openStream();

	// oboe::AudioStreamDataCallback -- runs on Oboe's real-time thread
	oboe::DataCallbackResult onAudioReady(oboe::AudioStream* stream, void* audioData, int32_t numFrames) override;

	// oboe::AudioStreamErrorCallback
	void onErrorAfterClose(oboe::AudioStream* stream, oboe::Result error) override;

	std::shared_ptr<oboe::AudioStream> m_stream;
	std::mutex m_streamMutex; // protects m_stream outside of the audio callback
	std::atomic<bool> m_wantRunning{false};
};

} // namespace lmms

#endif // LMMS_HAVE_OBOE
#endif // LMMS_AUDIO_OBOE_H
