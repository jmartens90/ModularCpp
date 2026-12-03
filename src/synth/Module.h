#ifndef SYNTH_MODULE_H
#define SYNTH_MODULE_H

#include "Param.h"
#include "Port.h"

#include <QString>
#include <memory>
#include <vector>

namespace synth {

// Spanningen in dit project (zoals in Eurorack, maar geschaald):
//   audio: -1 .. 1     cv (v/oct): 1.0 = één octaaf hoger     gate: hoog als > 0.5
constexpr float kGateHigh = 0.5f;

// Vereiste 8: 8. useful and correct abstract base class
// "Module is abstract (process() en typeName() zijn pure virtual): een 'module' op zich
// bestaat niet in een rack, enkel een vco, filter, envelope... Daarom kan je geen Module
// aanmaken, maar wel elke soort module via een Module-pointer in het rack bewaren."
//
// Vereiste 2: 2. useful and correct abstraction (explain why)
// "Het rack en de kabels moeten niet weten hoe een vco of filter klinkt. Module verbergt
// dat achter één eenvoudige vorm: ports (jacks), params (knoppen) en process(). Zo kan
// het rack elke module op dezelfde manier laten rekenen, en kan je een nieuwe module
// toevoegen zonder het rack te veranderen."
//
// Vereiste 6: 6. useful and correct object composition (explain why)
// "Een module BESTAAT uit zijn jacks en knoppen: m_inputs, m_outputs en m_params zijn
// eigen objecten (Port en Param) die de module bezit. Ze worden samen met de module
// gemaakt en vernietigd, net zoals bij een echte module waar de jacks in het paneel zitten."
class Module
{
public:
    Module(const QString &id, float sampleRate, int blockSize);
    virtual ~Module() = default;

    // een module is uniek in het rack (eigen kabels en toestand): niet kopiëren
    Module(const Module &) = delete;
    Module &operator=(const Module &) = delete;

    // rekent één blok audio uit: leest de ingangen, schrijft de uitgangen
    virtual void process(int frames) = 0;
    // de soort module, bv. "vco" (voor opslaan en het scherm)
    virtual QString typeName() const = 0;

    // Vereiste 9: 9. useful and correct virtual function
    // "reset() zet alle knoppen terug op hun standaardwaarde. Modules met een eigen
    // toestand (fase van een oscillator, stand van een envelope, geheugen van een filter)
    // overschrijven reset() om ook die toestand te wissen en roepen daarna Module::reset()
    // op. Het rack roept gewoon module->reset() op en krijgt automatisch de juiste versie."
    virtual void reset();

    const QString &id() const { return m_id; }
    float sampleRate() const { return m_sampleRate; }
    int blockSize() const { return m_blockSize; }

    Port *input(const QString &id);
    Port *output(const QString &id);
    Param *param(const QString &id);
    const std::vector<std::unique_ptr<Port>> &inputs() const { return m_inputs; }
    const std::vector<std::unique_ptr<Port>> &outputs() const { return m_outputs; }
    const std::vector<std::unique_ptr<Param>> &params() const { return m_params; }

protected:
    // enkel de afgeleide modules bouwen hun eigen paneel op
    Port *addInput(const QString &id);
    Port *addOutput(const QString &id);
    Param *addParam(const QString &id, float minimum, float maximum, float defaultValue, bool toggle = false);

private:
    QString m_id;
    float m_sampleRate;
    int m_blockSize;
    std::vector<std::unique_ptr<Port>> m_inputs;
    std::vector<std::unique_ptr<Port>> m_outputs;
    std::vector<std::unique_ptr<Param>> m_params;
};

} // namespace synth

#endif // SYNTH_MODULE_H
