#include "Port.h"

#include <algorithm>

namespace synth {

Port::Port(const QString &id, Direction direction, int blockSize)
    : m_id(id), m_direction(direction), m_buffer(static_cast<size_t>(blockSize), 0.0f)
{
}

void Port::clear()
{
    std::fill(m_buffer.begin(), m_buffer.end(), 0.0f);
}

void Port::add(const Port &source)
{
    const int n = std::min(size(), source.size());
    for (int i = 0; i < n; ++i)
        m_buffer[i] += source.m_buffer[i];
}

} // namespace synth
