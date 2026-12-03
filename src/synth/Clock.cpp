#include "Clock.h"

namespace synth {

Clock::Clock(const QString &id, float sampleRate, int blockSize)
    : Module(id, sampleRate, blockSize),
      m_bpm(addParam("bpm", 0.0f, 1.0f, 0.4f)),
      m_run(addParam("run", 0.0f, 1.0f, 1.0f, true)),
      m_quarter(addOutput("q")),
      m_eighth(addOutput("e")),
      m_sixteenth(addOutput("s")),
      m_bar(addOutput("bar"))
{
}

float Clock::bpm() const
{
    return 40.0f + 200.0f * m_bpm->value();
}

void Clock::process(int frames)
{
    float *q = m_quarter->data();
    float *e = m_eighth->data();
    float *s = m_sixteenth->data();
    float *bar = m_bar->data();

    if (m_run->value() < 0.5f) {
        for (int i = 0; i < frames; ++i)
            q[i] = e[i] = s[i] = bar[i] = 0.0f;
        return;
    }

    const float step = bpm() * 4.0f / 60.0f / sampleRate(); // zestienden per sample
    for (int i = 0; i < frames; ++i) {
        m_phase += step;
        if (m_phase >= 1.0f) {
            m_phase -= 1.0f;
            m_position = (m_position + 1) & 15;
        }
        // elke gate is hoog tijdens de eerste helft van zijn eigen lengte
        const float inQuarter = ((m_position & 3) + m_phase) / 4.0f;
        const float inEighth = ((m_position & 1) + m_phase) / 2.0f;
        const float inBar = (m_position + m_phase) / 16.0f;
        s[i] = m_phase < 0.5f ? 1.0f : 0.0f;
        e[i] = inEighth < 0.5f ? 1.0f : 0.0f;
        q[i] = inQuarter < 0.5f ? 1.0f : 0.0f;
        bar[i] = inBar < 0.125f ? 1.0f : 0.0f; // korte puls aan het begin van de maat
    }
}

void Clock::reset()
{
    m_phase = 0.0f;
    m_position = 0;
    Module::reset();
}

} // namespace synth
