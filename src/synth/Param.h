#ifndef SYNTH_PARAM_H
#define SYNTH_PARAM_H

#include <QString>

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
    Param(const QString &id, float minimum, float maximum, float defaultValue);

    const QString &id() const { return m_id; }
    float value() const { return m_value; }
    float minimum() const { return m_min; }
    float maximum() const { return m_max; }
    float defaultValue() const { return m_default; }

    void setValue(float value);
    void reset() { m_value = m_default; }

private:
    QString m_id;
    float m_min;
    float m_max;
    float m_default;
    float m_value;
};

} // namespace synth

#endif // SYNTH_PARAM_H
