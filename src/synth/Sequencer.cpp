#include "Sequencer.h"

#include <algorithm>
#include <cmath>

namespace synth {

namespace {
// pentatonisch over twee octaven (halve tonen), zoals de baby 8 op de website
constexpr std::array<int, 11> kScale = {0, 2, 4, 7, 9, 12, 14, 16, 19, 21, 24};
const std::array<float, Sequencer::kSteps> kDefaultSteps = {0.0f, 0.4f, 0.7f, 0.4f, 0.9f, 0.6f, 0.3f, 0.5f};
}

Sequencer::Sequencer(const QString &id, float sampleRate, int blockSize)
    : Module(id, sampleRate, blockSize)
{
    for (int i = 0; i < kSteps; ++i)
        m_stepKnobs[i] = addParam("s" + QString::number(i), 0.0f, 1.0f, kDefaultSteps[i]);
    m_rate = addParam("rate", 0.0f, 1.0f, 0.45f);
    m_run = addParam("run", 0.0f, 1.0f, 1.0f, true);
    m_clock = addInput("clk");
    m_cv = addOutput("cv");
    m_gate = addOutput("gate");
}

float Sequencer::noteForKnob(float knob)
{
    const int last = static_cast<int>(kScale.size()) - 1;
    const int index = std::clamp(static_cast<int>(std::lround(knob * last)), 0, last);
    return static_cast<float>(kScale[index]) / 12.0f;
}

void Sequencer::advance()
{
    m_step = (m_step + 1) % kSteps;
}

void Sequencer::process(int frames)
{
    const float *clock = m_clock->data();
    float *cv = m_cv->data();
    float *gate = m_gate->data();
    const bool running = m_run->value() >= 0.5f;
    const bool external = m_clock->isConnected();
    const float hz = 1.0f * std::pow(16.0f, m_rate->value()); // 1 .. 16 stappen per seconde

    for (int i = 0; i < frames; ++i) {
        if (running) {
            if (external) {
                const bool high = clock[i] > kGateHigh;
                if (high && !m_lastClock)
                    advance();
                m_lastClock = high;
                m_gateOpen = high; // de gate volgt de klok
            } else {
                m_phase += hz / sampleRate();
                if (m_phase >= 1.0f) {
                    m_phase -= 1.0f;
                    advance();
                }
                m_gateOpen = m_phase < 0.5f;
            }
        } else {
            m_gateOpen = false;
        }
        cv[i] = noteForKnob(m_stepKnobs[m_step]->value());
        gate[i] = m_gateOpen ? 1.0f : 0.0f;
    }
}

void Sequencer::reset()
{
    m_step = 0;
    m_phase = 0.0f;
    m_lastClock = false;
    m_gateOpen = false;
    Module::reset();
}

} // namespace synth
