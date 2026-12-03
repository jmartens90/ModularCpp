#ifndef SYNTH_MIXER_H
#define SYNTH_MIXER_H

#include "Module.h"

#include <array>

namespace synth {

// Telt vier ingangen ("1" tot "4") op. Knop "level", uitgang "out".
class Mixer : public Module
{
public:
    Mixer(const QString &id, float sampleRate, int blockSize);

    void process(int frames) override;
    QString typeName() const override { return QStringLiteral("mix"); }

    static constexpr int kInputs = 4;

private:
    Param *m_level;
    std::array<Port *, kInputs> m_channels{};
    Port *m_out;
};

} // namespace synth

#endif // SYNTH_MIXER_H
