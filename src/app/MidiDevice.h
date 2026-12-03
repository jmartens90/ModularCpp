#ifndef SYNTH_MIDIDEVICE_H
#define SYNTH_MIDIDEVICE_H

#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>
#include <memory>
#include <vector>

class RtMidiIn;

namespace synth {

// Een MIDI-keyboard (of ander MIDI-toestel) via de RtMidi-bibliotheek. Kijkt elke twee seconden
// of er een toestel bij kwam of verdween, opent automatisch het eerste, en zet binnenkomende
// berichten om in signalen (noteOn, noteOff, controlChange).
//
// Vereiste 58: 58. useful (non trivial) usage of an external library (not Qt)
// "Qt heeft geen MIDI-ingang. RtMidi (thirdparty/rtmidi) praat met het MIDI-systeem van elk
// platform (WinMM op Windows, CoreMIDI op macOS, ALSA op Linux, AMidi op Android) via één
// klasse, RtMidiIn. We gebruiken er toestellen mee opvragen, een poort openen en een callback
// die op de MIDI-thread van RtMidi elk binnenkomend bericht aflevert."
//
// Vereiste 59: 59. project that communicates (e.g. UART, BT) with hardware
// "De synth wordt bespeeld met een echt MIDI-keyboard (USB of een MIDI-interface). De
// MIDI-berichten (note on 0x90, note off 0x80, control change 0xB0) worden hieronder in
// handleMessage() ontleed en naar de midi-modules in het rack gestuurd. In- en uitpluggen
// terwijl de app draait wordt opgemerkt (refreshPorts elke 2 seconden)."
class MidiDevice : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("MidiDevice komt van SynthController.midi")

    Q_PROPERTY(QStringList ports READ ports NOTIFY portsChanged)
    Q_PROPERTY(int currentPort READ currentPort NOTIFY currentPortChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit MidiDevice(QObject *parent = nullptr);
    ~MidiDevice() override;

    const QStringList &ports() const { return m_ports; }
    int currentPort() const { return m_currentPort; }
    const QString &error() const { return m_error; }

    Q_INVOKABLE void openPort(int index);

signals:
    void portsChanged();
    void currentPortChanged();
    void errorChanged();

    // let op: worden uitgezonden op de MIDI-thread van RtMidi
    void noteOn(int note, int velocity);
    void noteOff(int note);
    void controlChange(int controller, int value);

private:
    void refreshPorts();
    void closePort();
    void setError(const QString &message);
    void handleMessage(const std::vector<unsigned char> &message);
    static void onMessage(double timeStamp, std::vector<unsigned char> *message, void *userData);

    std::unique_ptr<RtMidiIn> m_input;
    QStringList m_ports;
    int m_currentPort = -1;
    QString m_error;
    QTimer m_scanTimer;
};

} // namespace synth

#endif // SYNTH_MIDIDEVICE_H
