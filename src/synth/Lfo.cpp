#include "Lfo.h"

#include <cmath>

namespace synth {

Lfo::Lfo(const QString &id, float sampleRate, int blockSize)
    : Oscillator(id, sampleRate, blockSize, 0.05f, 20.0f)
{
}

float Lfo::shape(float phase) const
{
    return 1.0f - 4.0f * std::fabs(phase - 0.5f);
}

} // namespace synth
