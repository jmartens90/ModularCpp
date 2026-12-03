#ifndef SYNTH_SYNTHCONTROLLER_H
#define SYNTH_SYNTHCONTROLLER_H

#include "RackModel.h"
#include "synth/Rack.h"

#include <QObject>
#include <QThread>
#include <QtQml/qqmlregistration.h>
#include <memory>

namespace synth {

class AudioEngine;

// De brug tussen het QML-scherm en de synth. Bezit het rack en de audio-thread, en geeft het
// rack via 'rack' (een RackModel) door aan het scherm.
//
// Vereiste 51: 51. useful Qt class (self made)
// "SynthController is een eigen QObject-klasse die met QML_ELEMENT rechtstreeks in QML
// gebruikt wordt (SynthController { id: synth }). Hij maakt het rack en de audio-thread,
// geeft het rack als RackModel aan het scherm en zet de geluidskaart aan en uit met
// de playing-property. Zo blijft het scherm in QML en alle logica in C++."
class SynthController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(synth::RackModel *rack READ rackModel CONSTANT)

public:
    explicit SynthController(QObject *parent = nullptr);
    ~SynthController() override;

    bool isPlaying() const { return m_playing; }
    const QString &error() const { return m_error; }
    RackModel *rackModel() const { return m_rackModel; }

    Q_INVOKABLE void togglePlaying();

signals:
    void playingChanged();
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

    std::unique_ptr<Rack> m_rack;
    RackModel *m_rackModel = nullptr; // kind van dit object (Qt ruimt het op)
    QThread m_audioThread;
    AudioEngine *m_engine = nullptr; // leeft op m_audioThread, wordt daar opgeruimd (deleteLater)
    bool m_playing = false;
    QString m_error;
};

} // namespace synth

#endif // SYNTH_SYNTHCONTROLLER_H
