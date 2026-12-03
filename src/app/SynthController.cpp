#include "SynthController.h"

#include "PatchFile.h"
#include "synth/AudioEngine.h"
#include "synth/MidiIn.h"

#ifdef SYNTH_HAS_SERIALPORT
#include "SerialMidiDevice.h"
#endif

namespace synth {

namespace {
constexpr int kBlockSize = 256;

// een bestandsnaam uit het QML-bestandsvenster naar een std::filesystem::path, zonder dat
// accenten of andere tekens in de map verloren gaan (Windows werkt met wchar_t, de rest met UTF-8)
std::filesystem::path toPath(const QUrl &file)
{
    const QString local = file.isLocalFile() ? file.toLocalFile() : file.toString();
#ifdef _WIN32
    return std::filesystem::path(local.toStdWString());
#else
    return std::filesystem::path(local.toStdString());
#endif
}
} // namespace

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

    // MIDI: de signalen komen van de MIDI-thread en worden (queued) hier op de GUI-thread
    // afgehandeld, waar het rack niet tegelijk verandert terwijl we de midi-modules zoeken
    m_midi = new MidiDevice(this);
    connect(m_midi, &MidiDevice::noteOn, this, &SynthController::onNoteOn);
    connect(m_midi, &MidiDevice::noteOff, this, &SynthController::onNoteOff);
    connect(m_midi, &MidiDevice::controlChange, this, &SynthController::onControlChange);

#ifdef SYNTH_HAS_SERIALPORT
    // de PSoC 6-controller rechtstreeks via zijn COM-poort (zonder Hairless/loopMIDI);
    // zelfde slots als het MIDI-keyboard, dus beide kunnen tegelijk spelen
    m_serialMidi = new SerialMidiDevice(this);
    connect(m_serialMidi, &SerialMidiDevice::noteOn, this, &SynthController::onNoteOn);
    connect(m_serialMidi, &SerialMidiDevice::noteOff, this, &SynthController::onNoteOff);
    connect(m_serialMidi, &SerialMidiDevice::controlChange, this, &SynthController::onControlChange);
    connect(m_serialMidi, &SerialMidiDevice::portNameChanged, this, &SynthController::psocChanged);
    connect(m_serialMidi, &SerialMidiDevice::errorChanged, this, &SynthController::psocChanged);
#endif

    m_audioThread.setObjectName(QStringLiteral("audio"));
    m_audioThread.start(QThread::TimeCriticalPriority);

    // het geluid staat altijd aan: wat je hoort, hangt enkel af van de patch (zoals een echt rack)
    emit startAudio();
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

// Vereiste 27: 27. useful proven (dynamic) polymorphism
// "Het rack bewaart alle modules als Module-pointer. Een MIDI-noot is enkel voor de midi-
// modules bedoeld, en enkel MidiIn heeft noteOn(). Met dynamic_cast vragen we tijdens het
// draaien aan elke module of ze echt een MidiIn is: zo krijgt elke midi-module in het rack
// de noot, hoeveel het er ook zijn, en blijven alle andere modules onaangeroerd."
template <typename Action>
void SynthController::forEachMidiIn(Action action)
{
    for (const auto &module : m_rack->modules())
        if (auto *midiIn = dynamic_cast<MidiIn *>(module.get()))
            action(*midiIn);
}

void SynthController::onNoteOn(int note, int velocity)
{
    forEachMidiIn([=](MidiIn &m) { m.noteOn(static_cast<std::uint8_t>(note), static_cast<std::uint8_t>(velocity)); });
}

void SynthController::onNoteOff(int note)
{
    forEachMidiIn([=](MidiIn &m) { m.noteOff(static_cast<std::uint8_t>(note)); });
}

void SynthController::onControlChange(int controller, int value)
{
    forEachMidiIn([=](MidiIn &m) { m.controlChange(static_cast<std::uint8_t>(controller), static_cast<std::uint8_t>(value)); });
}

QString SynthController::psocPort() const
{
#ifdef SYNTH_HAS_SERIALPORT
    return m_serialMidi->portName();
#else
    return {};
#endif
}

QString SynthController::psocError() const
{
#ifdef SYNTH_HAS_SERIALPORT
    return m_serialMidi->error();
#else
    return {};
#endif
}

void SynthController::keyboardNote(int note, bool pressed)
{
    if (note < 0 || note > 127)
        return;
    if (pressed)
        onNoteOn(note, 100);
    else
        onNoteOff(note);
}

void SynthController::newPatch()
{
    m_rackModel->clear();
    setError(QString());
}

void SynthController::savePatch(const QUrl &file)
{
    std::filesystem::path path = toPath(file);
    if (path.extension() != ".json")
        path += ".patch.json";
    try {
        PatchFile::save(m_rackModel->toJson(), path);
    } catch (const PatchError &e) {
        setError(QString::fromUtf8(e.what()));
        return;
    }
    setError(QString());
    emit notice(tr("opgeslagen: %1").arg(QString::fromStdString(path.filename().u8string())));
}

void SynthController::loadPatch(const QUrl &file)
{
    const std::filesystem::path path = toPath(file);
    try {
        // eerst het hele bestand lezen en controleren: bij een fout blijft het huidige rack staan
        const QJsonObject patch = PatchFile::load(path);
        m_rackModel->fromJson(patch);
    } catch (const PatchError &e) {
        setError(QString::fromUtf8(e.what()));
        return;
    }
    setError(QString());
    emit notice(tr("geladen: %1").arg(QString::fromStdString(path.filename().u8string())));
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
