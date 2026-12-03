#ifndef SYNTH_LFO_H
#define SYNTH_LFO_H

#include "Oscillator.h"

namespace synth {

// Trage oscillator (0.05 tot 20 Hz) met een driehoeksgolf, om andere modules te moduleren.
class Lfo : public Oscillator
{
public:
    Lfo(const QString &id, float sampleRate, int blockSize);

    QString typeName() const override { return QStringLiteral("lfo"); }

protected:
    float shape(float phase) const override;
};

} // namespace synth

#endif // SYNTH_LFO_H
