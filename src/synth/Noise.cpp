#include "Noise.h"

namespace synth {

Noise::Noise(const QString &id, float sampleRate, int blockSize)
    : Module(id, sampleRate, blockSize),
      m_level(addParam("level", 0.0f, 1.0f, 0.5f)),
      m_out(addOutput("out")),
      m_random(std::random_device{}())
{
}

void Noise::process(int frames)
{
    const float level = m_level->value();
    float *out = m_out->data();
    for (int i = 0; i < frames; ++i)
        out[i] = m_distribution(m_random) * level;
}

} // namespace synth
