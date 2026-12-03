#ifndef SYNTH_VCO_H
#define SYNTH_VCO_H

#include "Oscillator.h"

namespace synth {

// De vco van het rack: knop "wave" morpht sinus → driehoek → zaagtand → blok (zoals de digitale vco op de website).
//
// Vereiste 4: 4. useful and correct inheritance (explain why)
// "Een vco IS een oscillator: hij erft van Oscillator de tune-knop, de v/oct- en fm-ingang,
// de uitgang en het laten lopen van de fase. Vco voegt enkel de wave-knop toe en
// overschrijft shape(). Zonder overerving zouden Vco, Lfo en Oscillator elk dezelfde
// toonhoogte-code moeten kopiëren."
class Vco : public Oscillator
{
public:
    Vco(const QString &id, float sampleRate, int blockSize);

    QString typeName() const override { return QStringLiteral("vco"); }

protected:
    float shape(float phase) const override;

private:
    Param *m_wave;
};

} // namespace synth

#endif // SYNTH_VCO_H
