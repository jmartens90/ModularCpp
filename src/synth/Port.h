#ifndef SYNTH_PORT_H
#define SYNTH_PORT_H

#include <QString>
#include <vector>

namespace synth {

// Een jack op een module. Een port houdt het signaal van één audioblok bij.
// Ingangen worden door het rack gevuld (som van alle kabels), uitgangen door de module zelf.
class Port
{
public:
    enum class Direction { Input, Output };

    Port(const QString &id, Direction direction, int blockSize);

    const QString &id() const { return m_id; }
    Direction direction() const { return m_direction; }
    bool isInput() const { return m_direction == Direction::Input; }
    bool isConnected() const { return m_connected; }
    void setConnected(bool connected) { m_connected = connected; }

    float *data() { return m_buffer.data(); }
    const float *data() const { return m_buffer.data(); }
    int size() const { return static_cast<int>(m_buffer.size()); }

    void clear();
    void add(const Port &source);

private:
    QString m_id;
    Direction m_direction;
    std::vector<float> m_buffer;
    bool m_connected = false;
};

} // namespace synth

#endif // SYNTH_PORT_H
