#ifndef SYNTH_SYNTHCONTROLLER_H
#define SYNTH_SYNTHCONTROLLER_H

#include "synth/Rack.h"

#include <QObject>
#include <QThread>
#include <QtQml/qqmlregistration.h>
#include <memory>

namespace synth {

class AudioEngine;
class Param;

// De brug tussen het QML-scherm en de synth. QML ziet enkel properties (playing, tune, ...)
// en signalen; de C++-kant beheert het rack en de audio-thread.
// Voorlopig een vaste demo-patch: klok → sequencer → vco → filter → vca (met envelope) → delay → out.
// Het volledige rack-scherm met eigen patches komt later.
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
    Q_PROPERTY(double cutoff READ cutoff WRITE setCutoff NOTIFY cutoffChanged)
    Q_PROPERTY(double tempo READ tempo WRITE setTempo NOTIFY tempoChanged)
    Q_PROPERTY(double frequency READ frequency NOTIFY tuneChanged)
    Q_PROPERTY(double bpm READ bpm NOTIFY tempoChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit SynthController(QObject *parent = nullptr);
    ~SynthController() override;

    bool isPlaying() const { return m_playing; }
    double tune() const;
    double wave() const;
    double volume() const;
    double cutoff() const;
    double tempo() const;
    double frequency() const;
    double bpm() const;
    const QString &error() const { return m_error; }

    void setTune(double value);
    void setWave(double value);
    void setVolume(double value);
    void setCutoff(double value);
    void setTempo(double value);

    Q_INVOKABLE void togglePlaying();

signals:
    void playingChanged();
    void tuneChanged();
    void waveChanged();
    void volumeChanged();
    void cutoffChanged();
    void tempoChanged();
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
    // de knop 'paramId' van module 'moduleId' in de demo-patch
    Param *knob(const QString &moduleId, const QString &paramId) const;
    // zet een knop en geeft true als de waarde echt veranderde (dan moet er een signaal weg)
    bool setKnob(const QString &moduleId, const QString &paramId, double value);

    std::unique_ptr<Rack> m_rack;
    QThread m_audioThread;
    AudioEngine *m_engine = nullptr; // leeft op m_audioThread, wordt daar opgeruimd (deleteLater)
    bool m_playing = false;
    QString m_error;
};

} // namespace synth

#endif // SYNTH_SYNTHCONTROLLER_H
