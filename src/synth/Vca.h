#ifndef SYNTH_VCA_H
#define SYNTH_VCA_H

#include "Module.h"

namespace synth {

// Volumeregelaar: out = in × (level + cv), begrensd tussen 0 en 1.
class Vca : public Module
{
public:
    Vca(const QString &id, float sampleRate, int blockSize);

    void process(int frames) override;
    QString typeName() const override { return QStringLiteral("vca"); }

private:
    Param *m_level;
    Port *m_in;
    Port *m_cv;
    Port *m_out;
};

} // namespace synth

#endif // SYNTH_VCA_H
