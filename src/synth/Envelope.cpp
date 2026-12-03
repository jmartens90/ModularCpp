#include "Envelope.h"

#include <algorithm>

namespace synth {

Envelope::Envelope(const QString &id, float sampleRate, int blockSize)
    : Module(id, sampleRate, blockSize),
      m_attack(addParam("att", 0.001f, 5.0f, 0.01f)),
      m_release(addParam("rel", 0.001f, 5.0f, 0.3f)),
      m_gate(addInput("gate")),
      m_out(addOutput("out"))
{
}

void Envelope::process(int frames)
{
    const float *gate = m_gate->data();
    float *out = m_out->data();
    const float up = 1.0f / (m_attack->value() * sampleRate());
    const float down = 1.0f / (m_release->value() * sampleRate());

    for (int i = 0; i < frames; ++i) {
        if (gate[i] > kGateHigh)
            m_level = std::min(1.0f, m_level + up);
        else
            m_level = std::max(0.0f, m_level - down);
        out[i] = m_level;
    }
}

void Envelope::reset()
{
    m_level = 0.0f;
    Module::reset();
}

} // namespace synth
