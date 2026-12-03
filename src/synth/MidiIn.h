#ifndef SYNTH_MIDIIN_H
#define SYNTH_MIDIIN_H

#include "Module.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

namespace synth {

// Zet MIDI-noten om in spanningen, zoals een MIDI-naar-CV-module.
// Uitgangen: "cv" (v/oct, middelste C = 0), "gate" (hoog zolang er een toets ingedrukt is),
// "vel" (aanslagsterkte 0..1) en "mod" (modulatiewiel 0..1).
// De noten komen van een andere thread (MIDI of het scherm), process() draait op de audio-thread.
class MidiIn : public Module
{
public:
    MidiIn(const QString &id, float sampleRate, int blockSize);

    void process(int frames) override;
    QString typeName() const override { return QStringLiteral("midi"); }
    void reset() override;

    void noteOn(std::uint8_t note, std::uint8_t velocity);
    void noteOff(std::uint8_t note);
    void controlChange(std::uint8_t controller, std::uint8_t value);
    void allNotesOff();

private:
    void publish(); // m_held → de atomics hieronder (onder m_mutex)

    Port *m_cv;
    Port *m_gate;
    Port *m_velocity;
    Port *m_mod;

    std::mutex m_mutex;
    std::vector<std::uint8_t> m_held; // ingedrukte toetsen; de laatste klinkt

    std::atomic<float> m_noteCv{0.0f};
    std::atomic<float> m_noteVelocity{0.0f};
    std::atomic<float> m_modWheel{0.0f};
    std::atomic<bool> m_gateOn{false};
    std::atomic<unsigned> m_noteCount{0}; // telt nieuwe aanslagen, om de gate even te onderbreken

    unsigned m_lastNoteCount = 0; // enkel op de audio-thread
    int m_gapSamples = 0;         // gate nog zoveel samples laag (zodat een envelope opnieuw start)
};

} // namespace synth

#endif // SYNTH_MIDIIN_H
