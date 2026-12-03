#include "Module.h"

namespace synth {

Module::Module(const QString &id, float sampleRate, int blockSize)
    : m_id(id), m_sampleRate(sampleRate), m_blockSize(blockSize)
{
}

void Module::reset()
{
    for (auto &p : m_params)
        p->reset();
}

Port *Module::input(const QString &id)
{
    for (auto &p : m_inputs)
        if (p->id() == id)
            return p.get();
    return nullptr;
}

Port *Module::output(const QString &id)
{
    for (auto &p : m_outputs)
        if (p->id() == id)
            return p.get();
    return nullptr;
}

Param *Module::param(const QString &id)
{
    for (auto &p : m_params)
        if (p->id() == id)
            return p.get();
    return nullptr;
}

Port *Module::addInput(const QString &id)
{
    m_inputs.push_back(std::make_unique<Port>(id, Port::Direction::Input, m_blockSize));
    return m_inputs.back().get();
}

Port *Module::addOutput(const QString &id)
{
    m_outputs.push_back(std::make_unique<Port>(id, Port::Direction::Output, m_blockSize));
    return m_outputs.back().get();
}

Param *Module::addParam(const QString &id, float minimum, float maximum, float defaultValue, bool toggle)
{
    m_params.push_back(std::make_unique<Param>(id, minimum, maximum, defaultValue, toggle));
    return m_params.back().get();
}

} // namespace synth
