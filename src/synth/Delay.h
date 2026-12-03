#ifndef SYNTH_DELAY_H
#define SYNTH_DELAY_H

#include "Module.h"
#include "RingBuffer.h"

namespace synth {

// Echo: speelt het signaal later nog eens af. Knoppen "time" (10 ms tot 1 s) en "fb" (hoeveel
// van de echo opnieuw in de echo gaat). Ingang "in", uitgang "out" (droog + echo).
class Delay : public Module
{
public:
    Delay(const QString &id, float sampleRate, int blockSize);

    void process(int frames) override;
    QString typeName() const override { return QStringLiteral("dly"); }
    void reset() override;

private:
    Param *m_time;
    Param *m_feedback;
    Port *m_in;
    Port *m_out;
    RingBuffer<float> m_buffer;
};

} // namespace synth

#endif // SYNTH_DELAY_H
