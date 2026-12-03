#ifndef SYNTH_NOISE_H
#define SYNTH_NOISE_H

#include "Module.h"

#include <random>

namespace synth {

// Witte ruis: elke sample een willekeurige waarde. Knop "level", uitgang "out".
class Noise : public Module
{
public:
    Noise(const QString &id, float sampleRate, int blockSize);

    void process(int frames) override;
    QString typeName() const override { return QStringLiteral("noise"); }

private:
    Param *m_level;
    Port *m_out;
    std::minstd_rand m_random;
    std::uniform_real_distribution<float> m_distribution{-1.0f, 1.0f};
};

} // namespace synth

#endif // SYNTH_NOISE_H
