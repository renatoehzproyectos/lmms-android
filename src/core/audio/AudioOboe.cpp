/*
 * AudioOboe.cpp - Android low-latency audio output via Google Oboe
 *
 * Part of the LMMS Android port. Licensed under the GNU GPL v2 or later, like LMMS.
 * STATUS: untested (written without access to a compiler or a device).
 */

#include "AudioOboe.h"

#ifdef LMMS_HAVE_OBOE

#include <QFormLayout>
#include <QLabel>
#include <cstring>

#include "AudioEngine.h"
#include "LmmsTypes.h"

namespace lmms
{

AudioOboe::AudioOboe(bool& successful, AudioEngine* audioEngine)
	: AudioDevice(DEFAULT_CHANNELS, audioEngine)
{
	// Playback only for now; capture via Oboe input streams is not implemented.
	m_supportsCapture = false;
	successful = openStream();
}

AudioOboe::~AudioOboe()
{
	m_wantRunning = false;
	std::lock_guard lock{m_streamMutex};
	if (m_stream)
	{
		m_stream->stop();
		m_stream->close();
		m_stream.reset();
	}
}

bool AudioOboe::openStream()
{
	oboe::AudioStreamBuilder builder;
	builder.setDirection(oboe::Direction::Output)
		->setPerformanceMode(oboe::PerformanceMode::LowLatency)
		->setSharingMode(oboe::SharingMode::Exclusive) // falls back to Shared if unavailable
		->setFormat(oboe::AudioFormat::Float)
		->setChannelCount(static_cast<int32_t>(channels()))
		->setSampleRate(static_cast<int32_t>(sampleRate()))
		// If the hardware runs at another rate (e.g. 48k vs 44.1k) let Oboe resample
		// so LMMS keeps rendering at the rate it was configured with.
		->setSampleRateConversionQuality(oboe::SampleRateConversionQuality::Medium)
		->setChannelConversionAllowed(true)
		->setUsage(oboe::Usage::Media)
		->setContentType(oboe::ContentType::Music)
		->setFramesPerDataCallback(static_cast<int32_t>(audioEngine()->framesPerAudioBuffer()))
		->setDataCallback(this)
		->setErrorCallback(this);

	std::shared_ptr<oboe::AudioStream> stream;
	const auto result = builder.openStream(stream);
	if (result != oboe::Result::OK)
	{
		qCritical("AudioOboe: could not open stream: %s", oboe::convertToText(result));
		return false;
	}

	qInfo("AudioOboe: api=%s rate=%d ch=%d framesPerBurst=%d bufferSize=%d sharing=%s",
		oboe::convertToText(stream->getAudioApi()), stream->getSampleRate(), stream->getChannelCount(),
		stream->getFramesPerBurst(), stream->getBufferSizeInFrames(),
		oboe::convertToText(stream->getSharingMode()));

	// Two bursts is the usual low-latency starting point; raised automatically on underruns
	// is NOT implemented yet (needs profiling on the device).
	stream->setBufferSizeInFrames(stream->getFramesPerBurst() * 2);

	std::lock_guard lock{m_streamMutex};
	m_stream = std::move(stream);
	return true;
}

void AudioOboe::startProcessingImpl()
{
	m_wantRunning = true;
	std::lock_guard lock{m_streamMutex};
	if (m_stream)
	{
		const auto r = m_stream->requestStart();
		if (r != oboe::Result::OK) { qWarning("AudioOboe: requestStart failed: %s", oboe::convertToText(r)); }
	}
}

void AudioOboe::stopProcessingImpl()
{
	m_wantRunning = false;
	std::lock_guard lock{m_streamMutex};
	if (m_stream) { m_stream->requestStop(); }
}

oboe::DataCallbackResult AudioOboe::onAudioReady(oboe::AudioStream* /*stream*/, void* audioData, int32_t numFrames)
{
	auto* out = static_cast<float*>(audioData);
	if (!isRunning())
	{
		std::memset(out, 0, sizeof(float) * static_cast<std::size_t>(numFrames) * channels());
		return oboe::DataCallbackResult::Continue;
	}

	audioEngine()->renderNextBuffer({out, channels(), static_cast<f_cnt_t>(numFrames)});
	return oboe::DataCallbackResult::Continue;
}

// Called after the stream was closed due to e.g. headphones unplugged / route change.
// Oboe invokes this from a separate thread, so reopening here is allowed.
void AudioOboe::onErrorAfterClose(oboe::AudioStream* /*stream*/, oboe::Result error)
{
	if (error != oboe::Result::ErrorDisconnected) { return; }
	qWarning("AudioOboe: stream disconnected, reopening");
	if (!openStream()) { return; }
	if (m_wantRunning)
	{
		std::lock_guard lock{m_streamMutex};
		if (m_stream) { m_stream->requestStart(); }
	}
}

AudioOboe::setupWidget::setupWidget(QWidget* parent)
	: AudioDeviceSetupWidget(AudioOboe::name(), parent)
{
	auto* form = new QFormLayout(this);
	form->addRow(new QLabel(tr("Uses the device's default output with Oboe's low-latency path (AAudio when available)."), this));
}

} // namespace lmms

#endif // LMMS_HAVE_OBOE
