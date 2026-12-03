#ifndef SYNTH_VCF_H
#define SYNTH_VCF_H

#include "Module.h"

namespace synth {

// Laagdoorlaatfilter (state-variable). Knoppen "cutoff" en "res", ingangen "in" en "cv", uitgang "out".
class Vcf : public Module
{
public:
    Vcf(const QString &id, float sampleRate, int blockSize);

    void process(int frames) override;
    QString typeName() const override { return QStringLiteral("vcf"); }
    void reset() override;

private:
    Param *m_cutoff;
    Param *m_res;
    Port *m_in;
    Port *m_cv;
    Port *m_out;
    float m_low = 0.0f;  // geheugen van het filter
    float m_band = 0.0f;
};

} // namespace synth

#endif // SYNTH_VCF_H
