#ifndef SYNTH_SERIALMIDIDEVICE_H
#define SYNTH_SERIALMIDIDEVICE_H

#include "synth/MidiParser.h"

#include <QObject>
#include <QSerialPort>
#include <QTimer>

namespace synth {

// Leest MIDI rechtstreeks van de COM-poort van de PSoC 6 (de KitProg3 USB-UART, 115200 baud),
// zodat er geen extra programma's (Hairless MIDI, loopMIDI) nodig zijn. Zoekt elke twee seconden
// naar het bord, opent het vanzelf en merkt het als het uitgetrokken wordt.
//
// Vereiste 59: 59. project that communicates (e.g. UART, BT) with hardware
// "De zelfgebouwde MIDI-controller (PSoC 6, zie firmware/psoc6-midi-controller) stuurt zijn
// noten over UART naar de KitProg-chip, die er een COM-poort van maakt. Deze klasse herkent
// die poort (Cypress/Infineon USB-id 0x04B4 of 'KitProg' in de naam), opent ze met QSerialPort
// op 115200 baud, 8N1, en geeft elke binnenkomende byte aan MidiParser, die er MIDI-berichten
// van maakt. Uittrekken wordt opgemerkt (ResourceError) en daarna wordt het bord terug gezocht."
class SerialMidiDevice : public QObject
{
    Q_OBJECT

public:
    explicit SerialMidiDevice(QObject *parent = nullptr);

    // leeg als er geen bord open is, anders bv. "COM5"
    QString portName() const { return m_port.isOpen() ? m_port.portName() : QString(); }
    const QString &error() const { return m_error; }

signals:
    void portNameChanged();
    void errorChanged();

    void noteOn(int note, int velocity);
    void noteOff(int note);
    void controlChange(int controller, int value);

private:
    void scan();
    void readBytes();
    void onPortError(QSerialPort::SerialPortError error);
    void closePort();
    void setError(const QString &message);

    QSerialPort m_port;
    QTimer m_scanTimer;
    MidiParser m_parser;
    QString m_error;
    QString m_failedPort; // poort die niet open wilde: niet elke 2 seconden opnieuw melden
};

} // namespace synth

#endif // SYNTH_SERIALMIDIDEVICE_H
