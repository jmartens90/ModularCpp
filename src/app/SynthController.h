#ifndef SYNTH_SYNTHCONTROLLER_H
#define SYNTH_SYNTHCONTROLLER_H

#include "MidiDevice.h"
#include "PatchLibrary.h"
#include "Tutorial.h"
#include "RackModel.h"
#include "synth/Rack.h"

#include <QObject>
#include <QThread>
#include <QtQml/qqmlregistration.h>
#include <memory>

namespace synth {

class AudioEngine;
class MidiIn;
class SerialMidiDevice;

// De brug tussen het QML-scherm en de synth. Bezit het rack en de audio-thread, en geeft het
// rack via 'rack' (een RackModel) door aan het scherm.
//
// Vereiste 51: 51. useful Qt class (self made)
// "SynthController is een eigen QObject-klasse die met QML_ELEMENT rechtstreeks in QML
// gebruikt wordt (SynthController { id: synth }). Hij maakt het rack en de audio-thread,
// geeft het rack als RackModel aan het scherm en start de geluidskaart zodra de app opent
// (playing en error tonen of dat gelukt is). Zo blijft het scherm in QML en alle logica in C++."
class SynthController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(synth::RackModel *rack READ rackModel CONSTANT)
    Q_PROPERTY(synth::MidiDevice *midi READ midiDevice CONSTANT)
    Q_PROPERTY(synth::PatchLibrary *patches READ patchLibrary CONSTANT)
    Q_PROPERTY(synth::Tutorial *tutorial READ tutorial CONSTANT)
    // de PSoC 6-controller op de COM-poort: poortnaam (leeg = niet gevonden) en foutmelding
    Q_PROPERTY(QString psocPort READ psocPort NOTIFY psocChanged)
    Q_PROPERTY(QString psocError READ psocError NOTIFY psocChanged)

public:
    explicit SynthController(QObject *parent = nullptr);
    ~SynthController() override;

    bool isPlaying() const { return m_playing; }
    const QString &error() const { return m_error; }
    RackModel *rackModel() const { return m_rackModel; }
    MidiDevice *midiDevice() const { return m_midi; }
    PatchLibrary *patchLibrary() const { return m_patches; }
    Tutorial *tutorial() const { return m_tutorial; }
    QString psocPort() const;
    QString psocError() const;

    // noten van het computertoetsenbord (of een klavier op het scherm), zoals een MIDI-keyboard
    Q_INVOKABLE void keyboardNote(int note, bool pressed);

    // leeg rack (opslaan en laden gaat via 'patches')
    Q_INVOKABLE void newPatch();

signals:
    void playingChanged();
    void errorChanged();
    void notice(const QString &text); // korte melding voor bovenaan het scherm
    void psocChanged();

    // naar de audio-thread (queued: wordt daar uitgevoerd)
    void startAudio();
    void stopAudio();

private slots:
    void onAudioStarted();
    void onAudioStopped();
    void onAudioError(const QString &message);
    void onNoteOn(int note, int velocity);
    void onNoteOff(int note);
    void onControlChange(int controller, int value);

private:
    void setError(const QString &message);
    template <typename Action>
    void forEachMidiIn(Action action);

    std::unique_ptr<Rack> m_rack;
    RackModel *m_rackModel = nullptr; // kind van dit object (Qt ruimt het op)
    MidiDevice *m_midi = nullptr;     // kind van dit object
    PatchLibrary *m_patches = nullptr; // kind van dit object
    Tutorial *m_tutorial = nullptr;    // kind van dit object
    SerialMidiDevice *m_serialMidi = nullptr; // kind; nullptr als Qt Serial Port ontbreekt
    QThread m_audioThread;
    AudioEngine *m_engine = nullptr; // leeft op m_audioThread, wordt daar opgeruimd (deleteLater)
    bool m_playing = false;
    QString m_error;
};

} // namespace synth

#endif // SYNTH_SYNTHCONTROLLER_H
