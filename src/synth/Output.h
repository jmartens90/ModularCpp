#ifndef SYNTH_OUTPUT_H
#define SYNTH_OUTPUT_H

#include "Module.h"

#include <vector>

namespace synth {

// De "out"-module: alles wat hier binnenkomt, gaat naar de speakers. Ingangen "in" en "in2", knop "vol".
class Output : public Module
{
public:
    Output(const QString &id, float sampleRate, int blockSize);

    void process(int frames) override;
    QString typeName() const override { return QStringLiteral("out"); }

    // het resultaat van het laatste blok (wat het rack naar de geluidskaart stuurt)
    const std::vector<float> &signal() const { return m_signal; }

private:
    Param *m_volume;
    Port *m_in;
    Port *m_in2;
    std::vector<float> m_signal;
};

} // namespace synth

#endif // SYNTH_OUTPUT_H
