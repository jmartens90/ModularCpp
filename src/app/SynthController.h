#ifndef SYNTH_SYNTHCONTROLLER_H
#define SYNTH_SYNTHCONTROLLER_H

#include "synth/Rack.h"

#include <QObject>
#include <QThread>
#include <QtQml/qqmlregistration.h>
#include <cmath>
#include <memory>

namespace synth {

class AudioEngine;
class Output;
class Vco;

// De brug tussen het QML-scherm en de synth. QML ziet enkel properties (playing, tune, ...)
// en signalen; de C++-kant beheert het rack en de audio-thread.
// Voorlopig een vaste patch: vco → out. In stap 4 komt het volledige rack-scherm.
//
// Vereiste 51: 51. useful Qt class (self made)
// "SynthController is een eigen QObject-klasse die met QML_ELEMENT rechtstreeks in QML
// gebruikt wordt (SynthController { id: synth }). Zijn Q_PROPERTY's koppelen de schuifjes
// op het scherm aan de knoppen (Param) van de modules, en hij start en stopt de audio-thread.
// Zo blijft het scherm in QML en alle logica in C++."
class SynthController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)
    Q_PROPERTY(double tune READ tune WRITE setTune NOTIFY tuneChanged)
    Q_PROPERTY(double wave READ wave WRITE setWave NOTIFY waveChanged)
    Q_PROPERTY(double volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(double frequency READ frequency NOTIFY tuneChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit SynthController(QObject *parent = nullptr);
    ~SynthController() override;

    bool isPlaying() const { return m_playing; }
    double tune() const;
    double wave() const;
    double volume() const;
    double frequency() const;
    const QString &error() const { return m_error; }

    void setTune(double value);
    void setWave(double value);
    void setVolume(double value);

    Q_INVOKABLE void togglePlaying();

signals:
    void playingChanged();
    void tuneChanged();
    void waveChanged();
    void volumeChanged();
    void errorChanged();

    // naar de audio-thread (queued: wordt daar uitgevoerd)
    void startAudio();
    void stopAudio();

private slots:
    void onAudioStarted();
    void onAudioStopped();
    void onAudioError(const QString &message);

private:
    void buildDemoPatch();
    void setError(const QString &message);
    static bool same(double a, double b) { return std::abs(a - b) < 1e-6; }

    std::unique_ptr<Rack> m_rack;
    Vco *m_vco = nullptr;     // eigendom van het rack
    Output *m_out = nullptr;  // eigendom van het rack
    QThread m_audioThread;
    AudioEngine *m_engine = nullptr; // leeft op m_audioThread, wordt daar opgeruimd (deleteLater)
    bool m_playing = false;
    QString m_error;
};

} // namespace synth

#endif // SYNTH_SYNTHCONTROLLER_H
