#include "SerialMidiDevice.h"

#include <QSerialPortInfo>

namespace synth {

namespace {
constexpr int kScanIntervalMs = 2000;
constexpr qint32 kBaudRate = 115200; // zelfde als MIDI_BAUD in de firmware (KitProg kan geen 31250)
constexpr quint16 kCypressVendorId = 0x04B4;

bool isKitProg(const QSerialPortInfo &info)
{
    if (info.hasVendorIdentifier() && info.vendorIdentifier() == kCypressVendorId)
        return true;
    return info.description().contains(QLatin1String("KitProg"), Qt::CaseInsensitive)
        || info.manufacturer().contains(QLatin1String("KitProg"), Qt::CaseInsensitive);
}
} // namespace

SerialMidiDevice::SerialMidiDevice(QObject *parent)
    : QObject(parent)
{
    connect(&m_port, &QSerialPort::readyRead, this, &SerialMidiDevice::readBytes);
    connect(&m_port, &QSerialPort::errorOccurred, this, &SerialMidiDevice::onPortError);
    connect(&m_scanTimer, &QTimer::timeout, this, &SerialMidiDevice::scan);
    m_scanTimer.start(kScanIntervalMs);
    scan();
}

void SerialMidiDevice::scan()
{
    if (m_port.isOpen())
        return;

    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
        if (!isKitProg(info))
            continue;

        m_port.setPort(info);
        m_port.setBaudRate(kBaudRate);
        m_port.setDataBits(QSerialPort::Data8);
        m_port.setParity(QSerialPort::NoParity);
        m_port.setStopBits(QSerialPort::OneStop);
        m_port.setFlowControl(QSerialPort::NoFlowControl);
        if (!m_port.open(QIODevice::ReadOnly)) {
            // meestal: een ander programma (Hairless, een seriële monitor) heeft de poort al
            if (m_failedPort != info.portName()) {
                m_failedPort = info.portName();
                setError(tr("PSoC op %1 kan niet open: %2").arg(info.portName(), m_port.errorString()));
            }
            continue;
        }
        m_failedPort.clear();
        m_parser.reset();
        m_port.clear(QSerialPort::Input); // oude bytes van voor het openen weggooien
        setError(QString());
        emit portNameChanged();
        return;
    }
}

void SerialMidiDevice::readBytes()
{
    const QByteArray bytes = m_port.readAll();
    MidiParser::Message message;
    for (const char c : bytes) {
        if (!m_parser.feed(static_cast<std::uint8_t>(c), message))
            continue;
        switch (message.type()) {
        case 0x90: emit noteOn(message.data1, message.data2); break; // aanslag 0 = loslaten, regelt MidiIn
        case 0x80: emit noteOff(message.data1); break;
        case 0xB0: emit controlChange(message.data1, message.data2); break;
        default: break;
        }
    }
}

void SerialMidiDevice::onPortError(QSerialPort::SerialPortError error)
{
    // ResourceError = bord uitgetrokken (of de USB-kabel kwam los)
    if (error == QSerialPort::ResourceError && m_port.isOpen()) {
        closePort();
        // de noten die nog aan stonden, krijgen nooit hun note off meer: alles loslaten
        emit controlChange(123, 0);
    }
}

void SerialMidiDevice::closePort()
{
    m_port.close();
    emit portNameChanged();
}

void SerialMidiDevice::setError(const QString &message)
{
    if (m_error == message)
        return;
    m_error = message;
    emit errorChanged();
}

} // namespace synth
