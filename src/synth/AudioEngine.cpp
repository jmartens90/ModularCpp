#include "AudioEngine.h"

#include "Rack.h"

#include <QAudioDevice>
#include <QAudioSink>
#include <QMediaDevices>
#include <algorithm>

namespace synth {

namespace {
constexpr int kPreferredRate = 48000;
constexpr double kBufferSeconds = 0.04; // ~40 ms: kort genoeg om te spelen, lang genoeg om niet te haperen
} // namespace

AudioEngine::AudioEngine(Rack &rack, const QAudioFormat &format)
    : m_rack(rack), m_format(format), m_block(static_cast<size_t>(rack.blockSize()), 0.0f)
{
}

AudioEngine::~AudioEngine()
{
    stop();
}

QAudioFormat AudioEngine::chooseFormat()
{
    const QAudioDevice device = QMediaDevices::defaultAudioOutput();
    QAudioFormat format = device.preferredFormat();
    if (device.isNull())
        format.setSampleRate(kPreferredRate);
    if (format.sampleRate() <= 0)
        format.setSampleRate(kPreferredRate);
    if (format.channelCount() <= 0)
        format.setChannelCount(2);

    format.setSampleFormat(QAudioFormat::Float);
    if (!device.isNull() && !device.isFormatSupported(format))
        format.setSampleFormat(QAudioFormat::Int16);
    return format;
}

void AudioEngine::start()
{
    if (m_sink)
        return;

    const QAudioDevice device = QMediaDevices::defaultAudioOutput();
    if (device.isNull()) {
        emit errorOccurred(tr("Geen geluidsuitgang gevonden."));
        return;
    }
    if (!device.isFormatSupported(m_format)) {
        emit errorOccurred(tr("De geluidsuitgang ondersteunt dit formaat niet."));
        return;
    }

    open(QIODevice::ReadOnly);
    m_sink = std::make_unique<QAudioSink>(device, m_format);
    m_sink->setBufferSize(static_cast<qsizetype>(m_format.bytesForDuration(static_cast<qint64>(kBufferSeconds * 1e6))));
    m_sink->start(this);

    if (m_sink->error() != QAudio::NoError) {
        m_sink.reset();
        close();
        emit errorOccurred(tr("De geluidsuitgang kon niet starten."));
        return;
    }
    emit started();
}

void AudioEngine::stop()
{
    if (!m_sink)
        return;
    m_sink->stop();
    m_sink.reset();
    close();
    emit stopped();
}

qint64 AudioEngine::bytesAvailable() const
{
    // een synth heeft altijd nieuwe samples klaar
    return m_format.bytesForDuration(static_cast<qint64>(kBufferSeconds * 1e6)) + QIODevice::bytesAvailable();
}

qint64 AudioEngine::readData(char *data, qint64 maxSize)
{
    const int channels = m_format.channelCount();
    const int bytesPerFrame = m_format.bytesPerFrame();
    if (bytesPerFrame <= 0)
        return 0;

    const qint64 totalFrames = maxSize / bytesPerFrame;
    qint64 done = 0;
    while (done < totalFrames) {
        const int frames = static_cast<int>(std::min<qint64>(totalFrames - done, m_rack.blockSize()));
        m_rack.process(m_block.data(), frames);

        // het rack is mono: dezelfde sample op elk kanaal
        for (int i = 0; i < frames; ++i) {
            const float sample = m_block[static_cast<size_t>(i)];
            for (int c = 0; c < channels; ++c) {
                const qint64 index = (done + i) * channels + c;
                if (m_format.sampleFormat() == QAudioFormat::Float)
                    reinterpret_cast<float *>(data)[index] = sample;
                else
                    reinterpret_cast<qint16 *>(data)[index] = static_cast<qint16>(sample * 32767.0f);
            }
        }
        done += frames;
    }
    return totalFrames * bytesPerFrame;
}

qint64 AudioEngine::writeData(const char *, qint64)
{
    return 0; // enkel lezen: de geluidskaart haalt samples, er wordt niets naar ons geschreven
}

} // namespace synth
