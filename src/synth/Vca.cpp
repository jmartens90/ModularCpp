#include "Vca.h"

#include <algorithm>

namespace synth {

Vca::Vca(const QString &id, float sampleRate, int blockSize)
    : Module(id, sampleRate, blockSize),
      m_level(addParam("level", 0.0f, 1.0f, 0.0f)),
      m_in(addInput("in")),
      m_cv(addInput("cv")),
      m_out(addOutput("out"))
{
}

void Vca::process(int frames)
{
    const float *in = m_in->data();
    const float *cv = m_cv->data();
    float *out = m_out->data();
    for (int i = 0; i < frames; ++i)
        out[i] = in[i] * std::clamp(m_level->value() + cv[i], 0.0f, 1.0f);
}

} // namespace synth
