#ifndef SYNTH_MIDIPARSER_H
#define SYNTH_MIDIPARSER_H

#include <cstdint>

namespace synth {

// Zet een losse stroom MIDI-bytes (zoals ze over een seriële poort binnenkomen) om in volledige
// berichten. Een MIDI-bericht is een statusbyte (bit 7 = 1, bv. 0x90 = note on op kanaal 1)
// gevolgd door één of twee databytes (bit 7 = 0). Ondersteunt "running status": een zender mag
// de statusbyte weglaten als die hetzelfde blijft, dan volgen alleen nog databytes.
// Bevat geen Qt, zodat het los te testen is.
class MidiParser
{
public:
    struct Message
    {
        std::uint8_t status = 0; // met kanaal, bv. 0x93
        std::uint8_t data1 = 0;
        std::uint8_t data2 = 0;

        std::uint8_t type() const { return status & 0xF0; }
        std::uint8_t channel() const { return status & 0x0F; }
    };

    // Geeft true als met deze byte een bericht compleet is; dat staat dan in 'out'.
    bool feed(std::uint8_t byte, Message &out);
    void reset();

private:
    static int dataLength(std::uint8_t status);

    std::uint8_t m_status = 0; // 0 = nog geen (geldige) status gezien
    std::uint8_t m_data[2] = {0, 0};
    int m_count = 0;
};

} // namespace synth

#endif // SYNTH_MIDIPARSER_H
