#include "Delay.h"

#include <algorithm>
#include <cmath>

namespace synth {

namespace {
constexpr float kMaxSeconds = 1.0f;
}

Delay::Delay(const QString &id, float sampleRate, int blockSize)
    : Module(id, sampleRate, blockSize),
      m_time(addParam("time", 0.0f, 1.0f, 0.45f)),
      m_feedback(addParam("fb", 0.0f, 0.95f, 0.4f)),
      m_in(addInput("in")),
      m_out(addOutput("out")),
      m_buffer(static_cast<std::size_t>(sampleRate * kMaxSeconds) + 1)
{
}

void Delay::process(int frames)
{
    const float *in = m_in->data();
    float *out = m_out->data();
    const float seconds = 0.01f * std::pow(kMaxSeconds / 0.01f, m_time->value());
    const auto delaySamples = static_cast<std::size_t>(seconds * sampleRate());
    const float feedback = m_feedback->value();

    for (int i = 0; i < frames; ++i) {
        const float echo = m_buffer.ago(delaySamples);
        m_buffer.push(in[i] + echo * feedback);
        out[i] = in[i] + echo;
    }
}

void Delay::reset()
{
    m_buffer.clear();
    Module::reset();
}

} // namespace synth
