#include "MidiDevice.h"

#include <RtMidi.h>

namespace synth {

namespace {
constexpr int kScanIntervalMs = 2000;
}

MidiDevice::MidiDevice(QObject *parent)
    : QObject(parent)
{
    // Vereiste 48: 48. useful exception handling
    // "RtMidi gooit een RtMidiError als het MIDI-systeem van de computer niet werkt of een
    // toestel niet geopend kan worden (bv. omdat een ander programma het al gebruikt).
    // Dat mag de synth niet laten crashen: we vangen de fout op, tonen de uitleg bovenaan
    // het scherm en de synth werkt verder zonder MIDI."
    try {
        m_input = std::make_unique<RtMidiIn>();
        m_input->setCallback(&MidiDevice::onMessage, this);
        m_input->ignoreTypes(true, true, true); // sysex, timing en active sensing: niet nodig
    } catch (const RtMidiError &e) {
        m_input.reset();
        setError(tr("MIDI werkt niet: %1").arg(QString::fromStdString(e.getMessage())));
        return;
    }

    refreshPorts();
    connect(&m_scanTimer, &QTimer::timeout, this, &MidiDevice::refreshPorts);
    m_scanTimer.start(kScanIntervalMs);
}

MidiDevice::~MidiDevice()
{
    closePort();
}

void MidiDevice::refreshPorts()
{
    if (!m_input)
        return;

    QStringList names;
    try {
        const unsigned count = m_input->getPortCount();
        for (unsigned i = 0; i < count; ++i)
            names << QString::fromStdString(m_input->getPortName(i));
    } catch (const RtMidiError &e) {
        setError(tr("MIDI-toestellen opvragen mislukt: %1").arg(QString::fromStdString(e.getMessage())));
        return;
    }
    if (names == m_ports)
        return;

    const QString openName = m_currentPort >= 0 && m_currentPort < m_ports.size() ? m_ports[m_currentPort] : QString();
    m_ports = names;
    emit portsChanged();

    // het open toestel staat misschien op een andere plaats in de lijst, of is weg
    const int newIndex = openName.isEmpty() ? -1 : m_ports.indexOf(openName);
    if (newIndex >= 0) {
        m_currentPort = newIndex;
        emit currentPortChanged();
    } else {
        closePort();
        if (!m_ports.isEmpty())
            openPort(0); // net ingeplugd: meteen gebruiken
    }
}

void MidiDevice::openPort(int index)
{
    if (!m_input || index < 0 || index >= m_ports.size() || index == m_currentPort)
        return;
    closePort();
    try {
        m_input->openPort(static_cast<unsigned>(index), "Modular Synth");
    } catch (const RtMidiError &e) {
        setError(tr("Kan %1 niet openen: %2").arg(m_ports[index], QString::fromStdString(e.getMessage())));
        return;
    }
    m_currentPort = index;
    setError(QString());
    emit currentPortChanged();
}

void MidiDevice::closePort()
{
    if (m_input && m_input->isPortOpen())
        m_input->closePort();
    if (m_currentPort != -1) {
        m_currentPort = -1;
        emit currentPortChanged();
    }
}

void MidiDevice::setError(const QString &message)
{
    if (m_error == message)
        return;
    m_error = message;
    emit errorChanged();
}

void MidiDevice::onMessage(double, std::vector<unsigned char> *message, void *userData)
{
    if (message && userData)
        static_cast<MidiDevice *>(userData)->handleMessage(*message);
}

void MidiDevice::handleMessage(const std::vector<unsigned char> &message)
{
    if (message.size() < 3)
        return;
    const int status = message[0] & 0xF0; // alle kanalen samen
    const int data1 = message[1];
    const int data2 = message[2];
    switch (status) {
    case 0x90: emit noteOn(data1, data2); break; // aanslag 0 = loslaten, regelt MidiIn
    case 0x80: emit noteOff(data1); break;
    case 0xB0: emit controlChange(data1, data2); break;
    default: break;
    }
}

} // namespace synth
