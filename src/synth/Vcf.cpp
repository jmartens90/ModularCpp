#include "Vcf.h"

#include <algorithm>
#include <cmath>

namespace synth {

Vcf::Vcf(const QString &id, float sampleRate, int blockSize)
    : Module(id, sampleRate, blockSize),
      m_cutoff(addParam("cutoff", 0.0f, 1.0f, 0.5f)),
      m_res(addParam("res", 0.0f, 1.0f, 0.3f)),
      m_in(addInput("in")),
      m_cv(addInput("cv")),
      m_out(addOutput("out"))
{
}

void Vcf::process(int frames)
{
    const float *in = m_in->data();
    const float *cv = m_cv->data();
    float *out = m_out->data();
    const float damping = 2.0f * (1.0f - 0.97f * m_res->value());
    const float maxHz = sampleRate() / 6.0f; // boven ~sr/6 wordt dit filter onstabiel

    for (int i = 0; i < frames; ++i) {
        // cutoff-knop + cv (1.0 = een octaaf), exponentieel van 20 Hz tot maxHz
        const float hz = std::min(20.0f * std::pow(1000.0f, m_cutoff->value()) * std::exp2(cv[i]), maxHz);
        const float f = 2.0f * std::sin(3.14159265f * hz / sampleRate());
        m_low += f * m_band;
        const float high = in[i] - m_low - damping * m_band;
        m_band += f * high;
        out[i] = m_low;
    }
}

void Vcf::reset()
{
    m_low = 0.0f;
    m_band = 0.0f;
    Module::reset();
}

} // namespace synth
