#include "Param.h"

#include <algorithm>

namespace synth {

Param::Param(const QString &id, float minimum, float maximum, float defaultValue, bool toggle)
    : m_id(id),
      m_min(minimum),
      m_max(maximum),
      m_default(std::clamp(defaultValue, minimum, maximum)),
      m_toggle(toggle),
      m_value(m_default)
{
}

void Param::setValue(float value)
{
    if (m_toggle)
        value = value >= 0.5f * (m_min + m_max) ? m_max : m_min; // een schakelaar staat aan of uit
    m_value.store(std::clamp(value, m_min, m_max), std::memory_order_relaxed);
}

} // namespace synth
