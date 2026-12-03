#ifndef SYNTH_SEQUENCER_H
#define SYNTH_SEQUENCER_H

#include "Module.h"

#include <array>
#include <cstdint>

namespace synth {

// "Baby 8": een sequencer met 8 stappen. Elke stapknop ("s0" tot "s7") kiest een noot uit een
// pentatonische toonladder over twee octaven. Uitgangen "cv" (v/oct, voor een vco) en "gate".
// Zit er een kabel in "clk", dan gaat hij een stap verder per klok-tik; anders op zijn eigen "rate".
class Sequencer : public Module
{
public:
    Sequencer(const QString &id, float sampleRate, int blockSize);

    void process(int frames) override;
    QString typeName() const override { return QStringLiteral("seq"); }
    void reset() override;

    static constexpr int kSteps = 8;
    int currentStep() const { return m_step; }
    // de cv (in octaven) die een stapknop met deze waarde geeft
    static float noteForKnob(float knob);

private:
    void advance();

    std::array<Param *, kSteps> m_stepKnobs{};
    Param *m_rate;
    Param *m_run;
    Port *m_clock;
    Port *m_cv;
    Port *m_gate;
    float m_phase = 0.0f;
    bool m_lastClock = false;
    bool m_gateOpen = false;

    // Vereiste 37: 37. 2 useful unsigned chars or other better usage of memory efficient type
    // "De sequencer heeft maar 8 stappen, dus de huidige stap past ruim in een std::uint8_t
    // (0..255) in plaats van een int van 4 bytes."
    std::uint8_t m_step = 0;
};

} // namespace synth

#endif // SYNTH_SEQUENCER_H
