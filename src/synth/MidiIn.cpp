#include "MidiIn.h"

#include <algorithm>

namespace synth {

namespace {
constexpr int kMiddleC = 60;
constexpr std::uint8_t kModWheel = 1;
constexpr std::uint8_t kAllNotesOff = 123;
constexpr float kRetriggerSeconds = 0.002f;
}

MidiIn::MidiIn(const QString &id, float sampleRate, int blockSize)
    : Module(id, sampleRate, blockSize),
      m_cv(addOutput("cv")),
      m_gate(addOutput("gate")),
      m_velocity(addOutput("vel")),
      m_mod(addOutput("mod"))
{
}

void MidiIn::noteOn(std::uint8_t note, std::uint8_t velocity)
{
    if (velocity == 0) { // veel keyboards sturen 'note on met aanslag 0' als note off
        noteOff(note);
        return;
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    m_held.erase(std::remove(m_held.begin(), m_held.end(), note), m_held.end());
    m_held.push_back(note);
    m_noteVelocity.store(velocity / 127.0f);
    m_noteCount.fetch_add(1);
    publish();
}

void MidiIn::noteOff(std::uint8_t note)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_held.erase(std::remove(m_held.begin(), m_held.end(), note), m_held.end());
    publish();
}

void MidiIn::controlChange(std::uint8_t controller, std::uint8_t value)
{
    if (controller == kModWheel)
        m_modWheel.store(value / 127.0f);
    else if (controller == kAllNotesOff)
        allNotesOff();
}

void MidiIn::allNotesOff()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_held.clear();
    publish();
}

void MidiIn::publish()
{
    m_gateOn.store(!m_held.empty());
    if (!m_held.empty()) // na het loslaten blijft de laatste noot staan (voor de release)
        m_noteCv.store((static_cast<int>(m_held.back()) - kMiddleC) / 12.0f);
}

void MidiIn::process(int frames)
{
    const unsigned count = m_noteCount.load();
    if (count != m_lastNoteCount) {
        m_lastNoteCount = count;
        m_gapSamples = static_cast<int>(kRetriggerSeconds * sampleRate());
    }

    const float cv = m_noteCv.load();
    const float velocity = m_noteVelocity.load();
    const float mod = m_modWheel.load();
    const bool gateOn = m_gateOn.load();

    float *cvOut = m_cv->data();
    float *gateOut = m_gate->data();
    float *velOut = m_velocity->data();
    float *modOut = m_mod->data();
    for (int i = 0; i < frames; ++i) {
        cvOut[i] = cv;
        velOut[i] = velocity;
        modOut[i] = mod;
        if (m_gapSamples > 0) {
            --m_gapSamples;
            gateOut[i] = 0.0f;
        } else {
            gateOut[i] = gateOn ? 1.0f : 0.0f;
        }
    }
}

void MidiIn::reset()
{
    allNotesOff();
    m_modWheel.store(0.0f);
    Module::reset();
}

} // namespace synth
