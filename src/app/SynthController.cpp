#include "SynthController.h"

#include "synth/AudioEngine.h"
#include "synth/Clock.h"
#include "synth/ModuleFactory.h"
#include "synth/Oscillator.h"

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
    for (const char *type : {"clock", "seq", "vco", "env", "vcf", "vca", "dly", "out"})
        m_rack->addModule(ModuleFactory::create(type, type, rate, block));

    const auto cable = [this](const char *from, const char *out, const char *to, const char *in) {
        m_rack->connect(m_rack->module(from), out, m_rack->module(to), in);
    };
    cable("clock", "e", "seq", "clk");
    cable("seq", "cv", "vco", "voct");
    cable("seq", "gate", "env", "gate");
    cable("vco", "out", "vcf", "in");
    cable("vcf", "out", "vca", "in");
    cable("env", "out", "vca", "cv");
    cable("vca", "out", "dly", "in");
    cable("dly", "out", "out", "in");

    knob("vco", "tune")->setValue(0.3f);
    knob("vco", "wave")->setValue(0.67f); // zaagtand: klinkt mooi door het filter
    knob("env", "rel")->setValue(0.15f);
    knob("dly", "fb")->setValue(0.3f);
    knob("out", "vol")->setValue(0.4f);
}

Param *SynthController::knob(const QString &moduleId, const QString &paramId) const
{
    Module *module = m_rack->module(moduleId);
    return module ? module->param(paramId) : nullptr;
}

bool SynthController::setKnob(const QString &moduleId, const QString &paramId, double value)
{
    Param *param = knob(moduleId, paramId);
    if (!param)
        return false;
    const float before = param->value();
    param->setValue(static_cast<float>(value));
    return param->value() != before;
}

double SynthController::tune() const { return knob("vco", "tune")->value(); }
double SynthController::wave() const { return knob("vco", "wave")->value(); }
double SynthController::volume() const { return knob("out", "vol")->value(); }
double SynthController::cutoff() const { return knob("vcf", "cutoff")->value(); }
double SynthController::tempo() const { return knob("clock", "bpm")->value(); }

double SynthController::frequency() const
{
    const auto *osc = dynamic_cast<const Oscillator *>(m_rack->module("vco"));
    return osc ? osc->baseFrequency() : 0.0;
}

double SynthController::bpm() const
{
    const auto *clock = dynamic_cast<const Clock *>(m_rack->module("clock"));
    return clock ? clock->bpm() : 0.0;
}

void SynthController::setTune(double value)
{
    if (setKnob("vco", "tune", value))
        emit tuneChanged();
}

void SynthController::setWave(double value)
{
    if (setKnob("vco", "wave", value))
        emit waveChanged();
}

void SynthController::setVolume(double value)
{
    if (setKnob("out", "vol", value))
        emit volumeChanged();
}

void SynthController::setCutoff(double value)
{
    if (setKnob("vcf", "cutoff", value))
        emit cutoffChanged();
}

void SynthController::setTempo(double value)
{
    if (setKnob("clock", "bpm", value))
        emit tempoChanged();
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
