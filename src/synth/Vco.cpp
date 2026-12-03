#include "Vco.h"

#include <algorithm>
#include <cmath>

namespace synth {

namespace {
constexpr float kTwoPi = 6.28318530718f;

float sine(float p) { return std::sin(kTwoPi * p); }
float triangle(float p) { return 1.0f - 4.0f * std::fabs(p - 0.5f); }
float saw(float p) { return 2.0f * p - 1.0f; }
float square(float p) { return p < 0.5f ? 1.0f : -1.0f; }
} // namespace

Vco::Vco(const QString &id, float sampleRate, int blockSize)
    : Oscillator(id, sampleRate, blockSize, 20.0f, 2000.0f),
      m_wave(addParam("wave", 0.0f, 1.0f, 0.0f))
{
}

float Vco::shape(float phase) const
{
    // wave 0..1 over drie overgangen: sin→tri, tri→saw, saw→sqr
    const float w = m_wave->value() * 3.0f;
    const int section = std::min(static_cast<int>(w), 2);
    const float mix = w - static_cast<float>(section);

    float a = 0.0f, b = 0.0f;
    switch (section) {
    case 0: a = sine(phase); b = triangle(phase); break;
    case 1: a = triangle(phase); b = saw(phase); break;
    default: a = saw(phase); b = square(phase); break;
    }
    return a + (b - a) * mix;
}

} // namespace synth
