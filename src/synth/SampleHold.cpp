#include "SampleHold.h"

#include <cmath>

namespace synth {

SampleHold::SampleHold(const QString &id, float sampleRate, int blockSize)
    : Module(id, sampleRate, blockSize),
      m_rate(addParam("rate", 0.0f, 1.0f, 0.4f)),
      m_in(addInput("in")),
      m_clock(addInput("clk")),
      m_out(addOutput("out"))
{
}

void SampleHold::process(int frames)
{
    const float *in = m_in->data();
    const float *clock = m_clock->data();
    float *out = m_out->data();
    const bool external = m_clock->isConnected();
    const float hz = 0.5f * std::pow(60.0f, m_rate->value()); // 0.5 .. 30 Hz

    for (int i = 0; i < frames; ++i) {
        bool tick = false;
        if (external) {
            const bool gate = clock[i] > kGateHigh;
            tick = gate && !m_lastGate; // enkel op de stijgende flank
            m_lastGate = gate;
        } else {
            m_phase += hz / sampleRate();
            if (m_phase >= 1.0f) {
                m_phase -= 1.0f;
                tick = true;
            }
        }
        if (tick)
            m_held = in[i];
        out[i] = m_held;
    }
}

void SampleHold::reset()
{
    m_held = 0.0f;
    m_phase = 0.0f;
    m_lastGate = false;
    Module::reset();
}

} // namespace synth
