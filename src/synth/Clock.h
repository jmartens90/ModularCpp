#ifndef SYNTH_CLOCK_H
#define SYNTH_CLOCK_H

#include "Module.h"

#include <cstdint>

namespace synth {

// Klok: geeft gates op vaste muzikale afstanden. Knoppen "bpm" (40 tot 240) en "run" (aan/uit).
// Uitgangen: "q" (kwartnoten), "e" (achtsten), "s" (zestienden) en "bar" (begin van elke maat).
class Clock : public Module
{
public:
    Clock(const QString &id, float sampleRate, int blockSize);

    void process(int frames) override;
    QString typeName() const override { return QStringLiteral("clock"); }
    void reset() override;

    float bpm() const;

private:
    Param *m_bpm;
    Param *m_run;
    Port *m_quarter;
    Port *m_eighth;
    Port *m_sixteenth;
    Port *m_bar;
    float m_phase = 0.0f; // positie binnen de huidige zestiende, 0..1

    // Vereiste 37: 37. 2 useful unsigned chars or other better usage of memory efficient type
    // "Een maat heeft 16 zestienden, dus de teller loopt enkel van 0 tot 15. Een std::uint8_t
    // (1 byte) is daarvoor groot genoeg; een int zou 4 bytes gebruiken voor niets. Met
    // '& 15' blijft hij vanzelf in de maat."
    std::uint8_t m_position = 0; // welke zestiende van de maat (0..15)
};

} // namespace synth

#endif // SYNTH_CLOCK_H
