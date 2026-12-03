#ifndef SYNTH_TUTORIAL_H
#define SYNTH_TUTORIAL_H

#include <QJsonArray>
#include <QJsonObject>
#include <QMap>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>
#include <functional>
#include <vector>

namespace synth {

class RackModel;

// Eén stap van de tutorial: één klein idee, met een opdracht die de app zelf nakijkt.
struct Step
{
    QString title;       // kop, bv. "Dit is een oscillator."
    QString text;        // korte uitleg (mag leeg zijn)
    QString task;        // de opdracht, bv. "vco out → out in"
    QStringList hints;   // het lampje toont ze een voor een
    QString aha;         // wat je leerde (na het lukken)
    QStringList highlight; // jacks en knoppen die oplichten, bv. "osc.out"
    QJsonArray setup;    // hoe de stap klaarstaat (kabel, knop, ...)
    bool puzzle = false; // opdracht en oplichten pas na de laatste hint
    bool last = false;
    std::function<bool()> isDone; // de controle, gemaakt uit de "done"-regel in lessons.json
};

// Een hoofdstuk: een eigen klein rack met enkel de modules die je nodig hebt.
struct Chapter
{
    QString name;
    QJsonObject patch; // modules en kabels, zoals een patchbestand
    std::vector<Step> steps;
};

// De tutorial (naar js/les.js van de website): hoofdstukken met stappen, geladen uit
// tutorial/lessons.json. Kijkt een paar keer per seconde of de opdracht gelukt is, toont
// hints, licht jacks en knoppen op en onthoudt waar je was (QSettings). Tijdens de tutorial
// wordt je eigen rack opzijgezet en daarna teruggezet.
class Tutorial : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Tutorial komt van SynthController.tutorial")

    Q_PROPERTY(bool active READ isActive NOTIFY changed)
    Q_PROPERTY(QStringList chapterNames READ chapterNames CONSTANT)
    Q_PROPERTY(int chapter READ chapter NOTIFY changed)
    Q_PROPERTY(int step READ step NOTIFY changed)
    Q_PROPERTY(int stepCount READ stepCount NOTIFY changed)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString text READ text NOTIFY changed)
    Q_PROPERTY(QString task READ task NOTIFY changed)
    Q_PROPERTY(bool taskVisible READ taskVisible NOTIFY changed)
    Q_PROPERTY(QStringList shownHints READ shownHints NOTIFY changed)
    Q_PROPERTY(bool moreHints READ moreHints NOTIFY changed)
    Q_PROPERTY(bool puzzle READ isPuzzle NOTIFY changed)
    Q_PROPERTY(bool done READ isDone NOTIFY changed)
    Q_PROPERTY(QString aha READ aha NOTIFY changed)
    Q_PROPERTY(bool last READ isLast NOTIFY changed)
    Q_PROPERTY(QStringList highlights READ highlights NOTIFY changed)

public:
    Tutorial(RackModel &rack, QObject *parent = nullptr);

    bool isActive() const { return m_active; }
    QStringList chapterNames() const;
    int chapter() const { return m_chapter; }
    int step() const { return m_step; }
    int stepCount() const;
    QString title() const { return current().title; }
    QString text() const { return current().text; }
    QString task() const { return current().task; }
    bool taskVisible() const;
    QStringList shownHints() const { return current().hints.mid(0, m_hintsShown); }
    bool moreHints() const { return !m_done && m_hintsShown < current().hints.size(); }
    bool isPuzzle() const { return current().puzzle; }
    bool isDone() const { return m_done; }
    QString aha() const { return current().aha; }
    bool isLast() const { return current().last; }
    QStringList highlights() const;

    Q_INVOKABLE void start();  // verder waar je was
    Q_INVOKABLE void stop();   // je eigen rack komt terug
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void showHint();
    Q_INVOKABLE void goToChapter(int chapter);

signals:
    void changed();
    void stepDone(); // voor een geluidje of animatie op het scherm

private:
    void loadLessons();
    std::function<bool()> makeCheck(const QJsonValue &rule);
    void enterStep(int chapter, int step, bool loadPatch);
    void runSetup(const QJsonArray &actions);
    void check();
    const Step &current() const;

    // "osc.out" → echte module-id + jack/knop
    QString moduleOf(const QString &ref) const;
    static QString portOf(const QString &ref);
    bool connected(const QString &from, const QString &to) const;
    double knob(const QString &ref) const;
    bool knobChanged(const QString &ref, double amount) const;

    RackModel &m_rack;
    std::vector<Chapter> m_chapters;
    QMap<QString, QString> m_ids;      // naam in lessons.json → id in het rack
    QMap<QString, double> m_snapshot;  // knopstanden bij het begin van de stap
    QJsonObject m_ownRack;             // jouw rack, opzij tijdens de tutorial
    QTimer m_checkTimer;
    int m_chapter = 0;
    int m_step = 0;
    int m_hintsShown = 0;
    bool m_active = false;
    bool m_done = false;
};

} // namespace synth

#endif // SYNTH_TUTORIAL_H
