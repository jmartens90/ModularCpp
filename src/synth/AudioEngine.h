#ifndef SYNTH_AUDIOENGINE_H
#define SYNTH_AUDIOENGINE_H

#include <QAudioFormat>
#include <QIODevice>
#include <memory>
#include <vector>

class QAudioSink;

namespace synth {

class Rack;

// Brug tussen het rack en de geluidskaart. De geluidskaart (QAudioSink) vraagt zelf om nieuwe
// samples door readData() op te roepen ("pull mode"); wij laten dan het rack een blok uitrekenen.
// Dit object leeft op een eigen thread (zie SynthController), zodat het geluid niet hapert als
// de gebruikersinterface even bezig is.
class AudioEngine : public QIODevice
{
    Q_OBJECT

public:
    AudioEngine(Rack &rack, const QAudioFormat &format);
    ~AudioEngine() override;

    // het formaat dat bij de standaard-geluidsuitgang past (float als het kan, anders 16 bit)
    static QAudioFormat chooseFormat();

    bool isSequential() const override { return true; }
    qint64 bytesAvailable() const override;

public slots:
    void start();
    void stop();

signals:
    void started();
    void stopped();
    void errorOccurred(const QString &message);

protected:
    qint64 readData(char *data, qint64 maxSize) override;
    qint64 writeData(const char *data, qint64 maxSize) override;

private:
    Rack &m_rack;
    QAudioFormat m_format;
    std::unique_ptr<QAudioSink> m_sink;
    std::vector<float> m_block;
};

} // namespace synth

#endif // SYNTH_AUDIOENGINE_H
