#ifndef SYNTH_ENVELOPE_H
#define SYNTH_ENVELOPE_H

#include "Module.h"

namespace synth {

// Attack/release-envelope: stijgt naar 1 zolang de gate hoog is, zakt terug naar 0 als ze laag wordt.
class Envelope : public Module
{
public:
    Envelope(const QString &id, float sampleRate, int blockSize);

    void process(int frames) override;
    QString typeName() const override { return QStringLiteral("env"); }
    void reset() override;

private:
    Param *m_attack;   // seconden
    Param *m_release;  // seconden
    Port *m_gate;
    Port *m_out;
    float m_level = 0.0f;
};

} // namespace synth

#endif // SYNTH_ENVELOPE_H
