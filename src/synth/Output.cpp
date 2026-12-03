#include "Output.h"

#include <algorithm>

namespace synth {

Output::Output(const QString &id, float sampleRate, int blockSize)
    : Module(id, sampleRate, blockSize),
      m_volume(addParam("vol", 0.0f, 1.0f, 0.7f)),
      m_in(addInput("in")),
      m_in2(addInput("in2")),
      m_signal(static_cast<size_t>(blockSize), 0.0f)
{
}

void Output::process(int frames)
{
    const float *a = m_in->data();
    const float *b = m_in2->data();
    const float vol = m_volume->value();
    for (int i = 0; i < frames; ++i)
        m_signal[i] = std::clamp((a[i] + b[i]) * vol, -1.0f, 1.0f); // nooit harder dan de geluidskaart aankan
}

} // namespace synth
