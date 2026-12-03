#ifndef SYNTH_RINGBUFFER_H
#define SYNTH_RINGBUFFER_H

#include <algorithm>
#include <cstddef>

namespace synth {

// Een ringbuffer: een vaste rij waarden waarin je steeds de oudste overschrijft.
// Ideaal voor een delay: schrijf elke sample erin en lees die van 'n samples geleden terug.
//
// Vereiste 34: 34. useful template function or class
// "RingBuffer<T> werkt voor elk type: de delay bewaart er float-samples in, maar een
// scope kan dezelfde klasse gebruiken voor de laatste waarden die hij tekent, en een
// MIDI-module voor binnenkomende noten. De ringlogica (index laten rondlopen) staat zo
// maar op één plaats."
template <typename T>
class RingBuffer
{
public:
    RingBuffer() = default;

    explicit RingBuffer(std::size_t capacity)
        : m_capacity(capacity)
    {
        // Vereiste 41: 41. dynamic memory allocation (new)
        // "Hoe groot de delay-buffer moet zijn, hangt af van de samplerate van de geluidskaart
        // (1 seconde = 44100 of 48000 samples) en is dus pas gekend als het programma loopt.
        // Daarom wordt hij hier met new[] op de heap aangemaakt."
        m_data = new T[capacity]();
    }

    RingBuffer(const RingBuffer &other)
        : m_capacity(other.m_capacity), m_write(other.m_write)
    {
        if (m_capacity > 0) {
            m_data = new T[m_capacity];
            std::copy(other.m_data, other.m_data + m_capacity, m_data);
        }
    }

    RingBuffer &operator=(RingBuffer other) // copy-and-swap: ook veilig bij a = a
    {
        std::swap(m_data, other.m_data);
        std::swap(m_capacity, other.m_capacity);
        std::swap(m_write, other.m_write);
        return *this;
    }

    ~RingBuffer()
    {
        // Vereiste 42: 42. dynamic memory removing (delete or kill children)
        // "De buffer van new[] wordt hier met delete[] vrijgegeven zodra de delay-module
        // uit het rack verdwijnt, anders zou elke verwijderde delay geheugen lekken."
        delete[] m_data;
    }

    std::size_t capacity() const { return m_capacity; }

    void push(const T &value)
    {
        if (m_capacity == 0)
            return;
        m_data[m_write] = value;
        m_write = (m_write + 1) % m_capacity;
    }

    // de waarde van 'age' pushes geleden (1 = de laatste)
    T ago(std::size_t age) const
    {
        if (m_capacity == 0)
            return T();
        age = std::clamp<std::size_t>(age, 1, m_capacity);
        return m_data[(m_write + m_capacity - age) % m_capacity];
    }

    void clear() { std::fill(m_data, m_data + m_capacity, T()); }

private:
    T *m_data = nullptr;
    std::size_t m_capacity = 0;
    std::size_t m_write = 0;
};

} // namespace synth

#endif // SYNTH_RINGBUFFER_H
