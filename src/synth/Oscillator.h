#ifndef SYNTH_OSCILLATOR_H
#define SYNTH_OSCILLATOR_H

#include "Module.h"

namespace synth {

// Een sinus-oscillator. Knop "tune", ingangen "voct" (1.0 = octaaf hoger) en "fm", uitgang "out".
//
// Vereiste 7: 7. useful and correct base class
// "Oscillator is een gewone (niet-abstracte) basisklasse: je kan hem zelf als sinus-module
// in het rack zetten, en hij regelt al het gemeenschappelijke werk van elke oscillator:
// toonhoogte uit de tune-knop en v/oct berekenen, de fase laten lopen en fm toepassen.
// Vco en Lfo erven dit en veranderen enkel de golfvorm en het toonbereik, zodat die
// rekenlogica maar één keer bestaat."
class Oscillator : public Module
{
public:
    Oscillator(const QString &id, float sampleRate, int blockSize,
               float lowestHz = 20.0f, float highestHz = 2000.0f);

    void process(int frames) override;
    QString typeName() const override { return QStringLiteral("sine"); }
    void reset() override;

    // frequentie in Hz bij de huidige tune-knop, zonder v/oct
    float baseFrequency() const;

protected:
    // de golfvorm: fase 0..1 in, sample -1..1 uit
    virtual float shape(float phase) const;

private:
    float m_lowestHz;
    float m_highestHz;
    float m_phase = 0.0f;
    Param *m_tune;
    Port *m_voct;
    Port *m_fm;
    Port *m_out;
};

} // namespace synth

#endif // SYNTH_OSCILLATOR_H
