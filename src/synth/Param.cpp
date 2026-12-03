#include "Param.h"

#include <algorithm>

namespace synth {

Param::Param(const QString &id, float minimum, float maximum, float defaultValue)
    : m_id(id),
      m_min(minimum),
      m_max(maximum),
      m_default(std::clamp(defaultValue, minimum, maximum)),
      m_value(m_default)
{
}

void Param::setValue(float value)
{
    m_value = std::clamp(value, m_min, m_max);
}

} // namespace synth
