#include "Mixer.h"

namespace synth {

Mixer::Mixer(const QString &id, float sampleRate, int blockSize)
    : Module(id, sampleRate, blockSize),
      m_level(addParam("level", 0.0f, 1.0f, 0.7f))
{
    for (int i = 0; i < kInputs; ++i)
        m_channels[i] = addInput(QString::number(i + 1));
    m_out = addOutput("out");
}

void Mixer::process(int frames)
{
    const float level = m_level->value();
    float *out = m_out->data();
    for (int i = 0; i < frames; ++i) {
        float sum = 0.0f;
        for (const Port *in : m_channels)
            sum += in->data()[i];
        out[i] = sum * level;
    }
}

} // namespace synth
