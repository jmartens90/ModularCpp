#include "Rack.h"

#include "Output.h"

#include <algorithm>

namespace synth {

Rack::Rack(float sampleRate, int blockSize)
    : m_sampleRate(sampleRate), m_blockSize(blockSize)
{
}

Module *Rack::addModule(std::unique_ptr<Module> module)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!module)
        return nullptr;
    Module *raw = module.get();
    if (auto *out = dynamic_cast<Output *>(raw))
        m_outputs.push_back(out);
    m_modules.push_back(std::move(module));
    return raw;
}

void Rack::removeModule(Module *module)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    // eerst alle kabels van en naar deze module weg, anders wijzen ze naar een verdwenen module
    m_cables.erase(std::remove_if(m_cables.begin(), m_cables.end(),
                                  [module](const Cable &c) { return c.fromModule == module || c.toModule == module; }),
                   m_cables.end());
    m_outputs.erase(std::remove(m_outputs.begin(), m_outputs.end(), module), m_outputs.end());
    m_modules.erase(std::remove_if(m_modules.begin(), m_modules.end(),
                                   [module](const std::unique_ptr<Module> &m) { return m.get() == module; }),
                    m_modules.end());
    refreshConnectedFlags();
}

Module *Rack::module(const QString &id) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto &m : m_modules)
        if (m->id() == id)
            return m.get();
    return nullptr;
}

bool Rack::connect(Module *from, const QString &outputId, Module *to, const QString &inputId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!from || !to)
        return false;
    Port *out = from->output(outputId);
    Port *in = to->input(inputId);
    if (!out || !in)
        return false;
    m_cables.push_back({from, out, to, in});
    refreshConnectedFlags();
    return true;
}

void Rack::disconnect(Module *to, const QString &inputId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    Port *in = to ? to->input(inputId) : nullptr;
    m_cables.erase(std::remove_if(m_cables.begin(), m_cables.end(),
                                  [in](const Cable &c) { return c.to == in; }),
                   m_cables.end());
    refreshConnectedFlags();
}

void Rack::disconnectOutput(Module *from, const QString &outputId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    Port *out = from ? from->output(outputId) : nullptr;
    m_cables.erase(std::remove_if(m_cables.begin(), m_cables.end(),
                                  [out](const Cable &c) { return c.from == out; }),
                   m_cables.end());
    refreshConnectedFlags();
}

void Rack::process(float *out, int frames)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    frames = std::min(frames, m_blockSize);

    // Vereiste 5: 5. useful and correct polymorphism (explain why)
    // "Het rack bewaart elke module als Module-pointer en roept voor allemaal gewoon
    // module->process() op. Door polymorfisme voert C++ telkens de juiste versie uit:
    // een Vco rekent een golf, een Vcf filtert, een Envelope volgt de gate. Het rack
    // hoeft dus niet te weten welke modules erin zitten, en de gebruiker kan ze in
    // eender welke combinatie patchen."
    for (const auto &module : m_modules) {
        // ingangen vullen: de som van alle kabels die erin steken
        for (const auto &in : module->inputs())
            in->clear();
        for (const Cable &c : m_cables)
            if (c.toModule == module.get())
                c.to->add(*c.from);

        module->process(frames);
    }

    std::fill(out, out + frames, 0.0f);
    for (const Output *o : m_outputs)
        for (int i = 0; i < frames; ++i)
            out[i] += o->signal()[i];
}

void Rack::reset()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto &m : m_modules)
        m->reset();
}

void Rack::refreshConnectedFlags()
{
    for (const auto &m : m_modules)
        for (const auto &in : m->inputs())
            in->setConnected(false);
    for (const Cable &c : m_cables)
        c.to->setConnected(true);
}

} // namespace synth
