#include "MidiParser.h"

namespace synth {

int MidiParser::dataLength(std::uint8_t status)
{
    switch (status & 0xF0) {
    case 0xC0: // program change
    case 0xD0: // channel pressure
        return 1;
    case 0x80: // note off
    case 0x90: // note on
    case 0xA0: // aftertouch
    case 0xB0: // control change
    case 0xE0: // pitch bend
        return 2;
    default:
        return -1; // systeemberichten (0xF0..0xF7): niet nodig voor de synth
    }
}

bool MidiParser::feed(std::uint8_t byte, Message &out)
{
    if (byte >= 0xF8)
        return false; // realtime (klok, active sensing) mag overal tussen staan: negeren

    if (byte & 0x80) {
        // nieuwe statusbyte: een half bericht ervoor is verloren
        m_status = dataLength(byte) > 0 ? byte : 0; // sysex e.d. onderbreekt running status
        m_count = 0;
        return false;
    }

    if (m_status == 0)
        return false; // databyte zonder status (bv. halverwege ingeplugd): overslaan

    m_data[m_count++] = byte;
    if (m_count < dataLength(m_status))
        return false;

    out.status = m_status;
    out.data1 = m_data[0];
    out.data2 = m_count > 1 ? m_data[1] : 0;
    m_count = 0; // status blijft staan voor running status
    return true;
}

void MidiParser::reset()
{
    m_status = 0;
    m_count = 0;
}

} // namespace synth
