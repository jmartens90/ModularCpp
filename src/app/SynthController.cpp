#include "SynthController.h"

#include "synth/AudioEngine.h"

namespace synth {

namespace {
constexpr int kBlockSize = 256;
}

SynthController::SynthController(QObject *parent)
    : QObject(parent)
{
    const QAudioFormat format = AudioEngine::chooseFormat();
    m_rack = std::make_unique<Rack>(static_cast<float>(format.sampleRate()), kBlockSize);
    m_rackModel = new RackModel(*m_rack, this);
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
    // een eenvoudige stem: klok → sequencer → vco → filter → vca (envelope) → delay → out
    RackModel &rack = *m_rackModel;
    const QString clock = rack.addModuleAt("clock", 0, 0);
    const QString seq = rack.addModuleAt("seq", 0, 6);
    const QString vco = rack.addModuleAt("vco", 0, 20);
    const QString env = rack.addModuleAt("env", 0, 28);
    const QString vcf = rack.addModuleAt("vcf", 0, 34);
    const QString vca = rack.addModuleAt("vca", 0, 42);
    const QString dly = rack.addModuleAt("dly", 0, 46);
    const QString out = rack.addModuleAt("out", 0, 52);

    rack.connectPorts(clock, "e", seq, "clk");
    rack.connectPorts(seq, "cv", vco, "voct");
    rack.connectPorts(seq, "gate", env, "gate");
    rack.connectPorts(vco, "out", vcf, "in");
    rack.connectPorts(vcf, "out", vca, "in");
    rack.connectPorts(env, "out", vca, "cv");
    rack.connectPorts(vca, "out", dly, "in");
    rack.connectPorts(dly, "out", out, "in");

    m_rack->module(vco)->param("tune")->setValue(0.3f);
    m_rack->module(vco)->param("wave")->setValue(0.67f); // zaagtand: klinkt mooi door het filter
    m_rack->module(env)->param("rel")->setValue(0.15f);
    m_rack->module(dly)->param("fb")->setValue(0.3f);
    m_rack->module(out)->param("vol")->setValue(0.4f);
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
