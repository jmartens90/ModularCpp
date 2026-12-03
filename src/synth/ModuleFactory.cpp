#include "ModuleFactory.h"

#include "Clock.h"
#include "Delay.h"
#include "Envelope.h"
#include "Lfo.h"
#include "MidiIn.h"
#include "Mixer.h"
#include "Noise.h"
#include "Oscillator.h"
#include "Output.h"
#include "SampleHold.h"
#include "Sequencer.h"
#include "Vca.h"
#include "Vcf.h"
#include "Vco.h"

#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace synth {

namespace {

using Maker = std::function<std::unique_ptr<Module>(const QString &, float, int)>;

// Vereiste 49: 49. useful usage of a lambda function
// "Elke soort module krijgt een korte lambda die hem aanmaakt. De template maker<T>()
// geeft voor elke klasse zo'n lambda terug, zodat de hele lijst met soorten één tabel is
// in plaats van een lange if/else-ketting. Een nieuwe module toevoegen = één regel."
template <typename T>
Maker maker()
{
    return [](const QString &id, float rate, int block) { return std::make_unique<T>(id, rate, block); };
}

const std::vector<std::pair<QString, Maker>> &registry()
{
    // static: wordt één keer opgebouwd, bij het eerste gebruik
    static const std::vector<std::pair<QString, Maker>> table = {
        {QStringLiteral("vco"), maker<Vco>()},
        {QStringLiteral("sine"), maker<Oscillator>()},
        {QStringLiteral("lfo"), maker<Lfo>()},
        {QStringLiteral("noise"), maker<Noise>()},
        {QStringLiteral("vcf"), maker<Vcf>()},
        {QStringLiteral("vca"), maker<Vca>()},
        {QStringLiteral("env"), maker<Envelope>()},
        {QStringLiteral("seq"), maker<Sequencer>()},
        {QStringLiteral("clock"), maker<Clock>()},
        {QStringLiteral("midi"), maker<MidiIn>()},
        {QStringLiteral("mix"), maker<Mixer>()},
        {QStringLiteral("sh"), maker<SampleHold>()},
        {QStringLiteral("dly"), maker<Delay>()},
        {QStringLiteral("out"), maker<Output>()},
    };
    return table;
}

} // namespace

std::unique_ptr<Module> ModuleFactory::create(const QString &type, const QString &id,
                                              float sampleRate, int blockSize)
{
    for (const auto &[name, make] : registry())
        if (name == type)
            return make(id, sampleRate, blockSize);
    throw std::invalid_argument("onbekende module: " + type.toStdString());
}

bool ModuleFactory::exists(const QString &type)
{
    return types().contains(type);
}

QStringList ModuleFactory::types()
{
    QStringList list;
    for (const auto &entry : registry())
        list << entry.first;
    return list;
}

} // namespace synth
