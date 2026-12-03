#ifndef SYNTH_PARAM_H
#define SYNTH_PARAM_H

#include <QString>
#include <atomic>

namespace synth {

// Een knop op een module: een waarde die altijd tussen min en max blijft.
//
// Vereiste 3: 3. useful and correct encapsulation (explain why)
// "m_value is private en kan enkel via setValue() veranderen. setValue() klemt de waarde
// tussen m_min en m_max, dus een knop kan nooit een ongeldige waarde krijgen (bv. een
// negatieve resonantie of een volume boven 1), ook niet als de QML-knop of een geladen
// patch een foute waarde doorgeeft. De modules kunnen de waarde lezen maar nooit buiten
// de grenzen zetten."
class Param
{
public:
    // toggle = true: een aan/uit-knop (0 of 1) in plaats van een draaiknop
    Param(const QString &id, float minimum, float maximum, float defaultValue, bool toggle = false);

    const QString &id() const { return m_id; }
    float value() const { return m_value.load(std::memory_order_relaxed); }
    float minimum() const { return m_min; }
    float maximum() const { return m_max; }
    float defaultValue() const { return m_default; }
    bool isToggle() const { return m_toggle; }

    void setValue(float value);
    void reset() { m_value.store(m_default, std::memory_order_relaxed); }

private:
    QString m_id;
    float m_min;
    float m_max;
    float m_default;
    bool m_toggle;
    // atomic: de knop wordt op de GUI-thread gedraaid en tegelijk op de audio-thread gelezen
    std::atomic<float> m_value;
};

} // namespace synth

#endif // SYNTH_PARAM_H
