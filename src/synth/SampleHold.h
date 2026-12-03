#ifndef SYNTH_SAMPLEHOLD_H
#define SYNTH_SAMPLEHOLD_H

#include "Module.h"

namespace synth {

// Sample & hold: onthoudt de waarde van "in" telkens de klok tikt en houdt die vast tot de volgende tik.
// Zit er geen kabel in "clk", dan tikt een eigen klok op het tempo van de knop "rate" (0.5 tot 30 Hz).
// Met ruis op "in" geeft dat de bekende willekeurige 'computer'-melodieën.
class SampleHold : public Module
{
public:
    SampleHold(const QString &id, float sampleRate, int blockSize);

    void process(int frames) override;
    QString typeName() const override { return QStringLiteral("sh"); }
    void reset() override;

private:
    Param *m_rate;
    Port *m_in;
    Port *m_clock;
    Port *m_out;
    float m_held = 0.0f;
    float m_phase = 0.0f;   // eigen klok
    bool m_lastGate = false;
};

} // namespace synth

#endif // SYNTH_SAMPLEHOLD_H
