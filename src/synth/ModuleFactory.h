#ifndef SYNTH_MODULEFACTORY_H
#define SYNTH_MODULEFACTORY_H

#include "Module.h"

#include <QStringList>
#include <memory>

namespace synth {

// Maakt een module aan op basis van zijn soort ("vco", "vcf", ...). Het rack-scherm (module uit
// de lade slepen) en het laden van een patch kennen enkel die naam, niet de C++-klasse.
class ModuleFactory
{
public:
    // gooit std::invalid_argument als de soort niet bestaat
    static std::unique_ptr<Module> create(const QString &type, const QString &id,
                                          float sampleRate, int blockSize);
    static bool exists(const QString &type);
    // alle soorten, in de volgorde van de lade
    static QStringList types();
};

} // namespace synth

#endif // SYNTH_MODULEFACTORY_H
