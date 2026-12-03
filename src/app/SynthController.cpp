#include "SynthController.h"

#include "synth/AudioEngine.h"
#include "synth/Output.h"
#include "synth/Vco.h"

namespace synth {

namespace {
constexpr int kBlockSize = 256;
}

SynthController::SynthController(QObject *parent)
    : QObject(parent)
{
    const QAudioFormat format = AudioEngine::chooseFormat();
    m_rack = std::make_unique<Rack>(static_cast<float>(format.sampleRate()), kBlockSize);
    buildDemoPatch();

    // Vereiste 50: 50. useful usage of threads
    // "De audio draait op een eigen QThread. De geluidskaart vraagt elke paar milliseconden
    // nieuwe samples; als dat op de GUI-thread zou gebeuren, hoor je tikken zodra het scherm
    // even bezig is (een venster verslepen, een module tekenen). Op een aparte thread blijft
    // het geluid doorlopen. Het rack beschermt zich met een mutex en de knoppen zijn atomic."
    m_engine = new AudioEngine(*m_rack, format);
    m_engine->moveToThread(&m_audioThread);
    connect(&m_audioThread, &QThread::finished, m_engine, &QObject::deleteLater);

    // Vereiste 52: 52. useful usage of signals/slots
    // "De GUI-thread en de audio-thread mogen elkaars functies niet rechtstreeks oproepen.
    // Met signals/slots over threads heen (queued connection) vraagt de controller de
    // audio-thread om te starten of te stoppen, en meldt de engine terug of dat gelukt is
    // of welke fout er was. Het QML-scherm luistert op zijn beurt naar playingChanged en
    // errorChanged om de knop en de foutmelding bij te werken."
    connect(this, &SynthController::startAudio, m_engine, &AudioEngine::start);
    connect(this, &SynthController::stopAudio, m_engine, &AudioEngine::stop);
    connect(m_engine, &AudioEngine::started, this, &SynthController::onAudioStarted);
    connect(m_engine, &AudioEngine::stopped, this, &SynthController::onAudioStopped);
    connect(m_engine, &AudioEngine::errorOccurred, this, &SynthController::onAudioError);

    m_audioThread.setObjectName(QStringLiteral("audio"));
    m_audioThread.start(QThread::TimeCriticalPriority);
}

SynthController::~SynthController()
{
    // de engine stopt de geluidskaart in zijn eigen thread; daarna mag het rack weg
    QMetaObject::invokeMethod(m_engine, &AudioEngine::stop, Qt::BlockingQueuedConnection);
    m_audioThread.quit();
    m_audioThread.wait();
}

void SynthController::buildDemoPatch()
{
    const float rate = m_rack->sampleRate();
    const int block = m_rack->blockSize();
    auto vco = std::make_unique<Vco>(QStringLiteral("vco"), rate, block);
    auto out = std::make_unique<Output>(QStringLiteral("out"), rate, block);
    m_vco = vco.get();
    m_out = out.get();
    m_rack->addModule(std::move(vco));
    m_rack->addModule(std::move(out));
    m_rack->connect(m_vco, QStringLiteral("out"), m_out, QStringLiteral("in"));
    m_out->param(QStringLiteral("vol"))->setValue(0.3f);
}

double SynthController::tune() const { return m_vco->param(QStringLiteral("tune"))->value(); }
double SynthController::wave() const { return m_vco->param(QStringLiteral("wave"))->value(); }
double SynthController::volume() const { return m_out->param(QStringLiteral("vol"))->value(); }

double SynthController::frequency() const
{
    return m_vco->baseFrequency();
}

void SynthController::setTune(double value)
{
    if (same(tune(), value))
        return;
    m_vco->param(QStringLiteral("tune"))->setValue(static_cast<float>(value));
    emit tuneChanged();
}

void SynthController::setWave(double value)
{
    if (same(wave(), value))
        return;
    m_vco->param(QStringLiteral("wave"))->setValue(static_cast<float>(value));
    emit waveChanged();
}

void SynthController::setVolume(double value)
{
    if (same(volume(), value))
        return;
    m_out->param(QStringLiteral("vol"))->setValue(static_cast<float>(value));
    emit volumeChanged();
}

void SynthController::togglePlaying()
{
    setError(QString());
    if (m_playing)
        emit stopAudio();
    else
        emit startAudio();
}

void SynthController::onAudioStarted()
{
    m_playing = true;
    emit playingChanged();
}

void SynthController::onAudioStopped()
{
    m_playing = false;
    emit playingChanged();
}

void SynthController::onAudioError(const QString &message)
{
    setError(message);
    if (m_playing) {
        m_playing = false;
        emit playingChanged();
    }
}

void SynthController::setError(const QString &message)
{
    if (m_error == message)
        return;
    m_error = message;
    emit errorChanged();
}

} // namespace synth
