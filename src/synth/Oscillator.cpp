#include "Oscillator.h"

#include <cmath>

namespace synth {

namespace {
constexpr float kTwoPi = 6.28318530718f;
}

Oscillator::Oscillator(const QString &id, float sampleRate, int blockSize,
                       float lowestHz, float highestHz)
    : Module(id, sampleRate, blockSize),
      m_lowestHz(lowestHz),
      m_highestHz(highestHz),
      m_tune(addParam("tune", 0.0f, 1.0f, 0.4f)),
      m_voct(addInput("voct")),
      m_fm(addInput("fm")),
      m_out(addOutput("out"))
{
}

float Oscillator::baseFrequency() const
{
    // exponentieel: de knop voelt overal even 'muzikaal' aan
    return m_lowestHz * std::pow(m_highestHz / m_lowestHz, m_tune->value());
}

void Oscillator::process(int frames)
{
    const float base = baseFrequency();
    const float *voct = m_voct->data();
    const float *fm = m_fm->data();
    float *out = m_out->data();

    for (int i = 0; i < frames; ++i) {
        const float hz = base * std::exp2(voct[i]) * (1.0f + fm[i]);
        m_phase += hz / sampleRate();
        m_phase -= std::floor(m_phase); // blijft tussen 0 en 1, ook bij negatieve fm
        out[i] = shape(m_phase);
    }
}

void Oscillator::reset()
{
    m_phase = 0.0f;
    Module::reset();
}

float Oscillator::shape(float phase) const
{
    return std::sin(kTwoPi * phase);
}

} // namespace synth
