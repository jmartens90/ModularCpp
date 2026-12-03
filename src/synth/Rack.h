#ifndef SYNTH_RACK_H
#define SYNTH_RACK_H

#include "Cable.h"
#include "Module.h"

#include <memory>
#include <mutex>
#include <vector>

namespace synth {

class Output;

// Het rack: bezit alle modules en kabels en rekent ze blok per blok uit.
// process() draait op de audio-thread, de rest op de GUI-thread: een mutex zorgt dat het rack
// nooit verandert (module of kabel erbij/eraf) terwijl het een blok aan het uitrekenen is.
class Rack
{
public:
    Rack(float sampleRate, int blockSize);

    float sampleRate() const { return m_sampleRate; }
    int blockSize() const { return m_blockSize; }

    // het rack neemt de module over en geeft een gewone pointer terug om ermee te werken
    Module *addModule(std::unique_ptr<Module> module);
    void removeModule(Module *module);
    Module *module(const QString &id) const;
    const std::vector<std::unique_ptr<Module>> &modules() const { return m_modules; }

    // kabel van uitgang naar ingang; false als een van de jacks niet bestaat
    bool connect(Module *from, const QString &outputId, Module *to, const QString &inputId);
    void disconnect(Module *to, const QString &inputId);
    // alle kabels die uit deze uitgang vertrekken
    void disconnectOutput(Module *from, const QString &outputId);
    const std::vector<Cable> &cables() const { return m_cables; }

    // rekent 'frames' samples uit (max blockSize) en schrijft de som van alle out-modules naar 'out'
    void process(float *out, int frames);
    void reset();

private:
    void refreshConnectedFlags();

    float m_sampleRate;
    int m_blockSize;
    std::vector<std::unique_ptr<Module>> m_modules;
    std::vector<Cable> m_cables;
    std::vector<Output *> m_outputs;
    mutable std::mutex m_mutex;
};

} // namespace synth

#endif // SYNTH_RACK_H
