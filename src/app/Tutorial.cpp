#include "Tutorial.h"

#include "PatchFile.h"
#include "RackModel.h"

#include <QFile>
#include <QJsonDocument>
#include <QSettings>
#include <cmath>

namespace synth {

namespace {
constexpr int kCheckIntervalMs = 150;
constexpr int kAutoNextMs = 900;

QStringList toStringList(const QJsonValue &value)
{
    QStringList list;
    for (const QJsonValue &v : value.toArray())
        list << v.toString();
    return list;
}
} // namespace

Tutorial::Tutorial(RackModel &rack, QObject *parent)
    : QObject(parent), m_rack(rack)
{
    loadLessons();
    connect(&m_checkTimer, &QTimer::timeout, this, &Tutorial::check);
}

void Tutorial::loadLessons()
{
    QFile file(QStringLiteral(":/tutorial/lessons.json"));
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonArray chapters = QJsonDocument::fromJson(file.readAll()).object().value(QStringLiteral("chapters")).toArray();
    for (const QJsonValue &c : chapters) {
        const QJsonObject json = c.toObject();
        Chapter chapter;
        chapter.name = json.value(QStringLiteral("name")).toString();
        chapter.patch = QJsonObject{{"modules", json.value(QStringLiteral("modules"))},
                                    {"cables", json.value(QStringLiteral("cables"))}};
        for (const QJsonValue &s : json.value(QStringLiteral("steps")).toArray()) {
            const QJsonObject step = s.toObject();
            Step st;
            st.title = step.value(QStringLiteral("title")).toString();
            st.text = step.value(QStringLiteral("text")).toString();
            st.task = step.value(QStringLiteral("task")).toString();
            st.hints = toStringList(step.value(QStringLiteral("hints")));
            st.aha = step.value(QStringLiteral("aha")).toString();
            st.highlight = toStringList(step.value(QStringLiteral("highlight")));
            st.setup = step.value(QStringLiteral("setup")).toArray();
            st.puzzle = step.value(QStringLiteral("puzzle")).toBool();
            st.last = step.value(QStringLiteral("last")).toBool();
            st.isDone = makeCheck(step.value(QStringLiteral("done")));
            chapter.steps.push_back(std::move(st));
        }
        if (!chapter.steps.empty())
            m_chapters.push_back(std::move(chapter));
    }
}

// Vereiste 49: 49. useful usage of a lambda function
// "Elke stap van de tutorial heeft een controle: 'ligt deze kabel?', 'staat die knop open?'.
// In lessons.json staat die als korte regel, bv. ["cable", "osc.out", "vca.in"] of
// ["all", regel1, regel2]. makeCheck zet zo'n regel om in een lambda die later, een paar keer
// per seconde, het rack bekijkt. Samengestelde regels (all, any, not) zijn lambdas die andere
// lambdas oproepen, zodat elke opdracht uit kleine stukjes gebouwd kan worden zonder voor elke
// stap een eigen functie te schrijven."
std::function<bool()> Tutorial::makeCheck(const QJsonValue &rule)
{
    const QJsonArray r = rule.toArray();
    const QString kind = r.at(0).toString();
    const QString a = r.at(1).toString();
    const QString b = r.at(2).toString();

    if (kind == QLatin1String("cable"))
        return [this, a, b] { return connected(a, b); };
    if (kind == QLatin1String("toOut")) // naar een van de twee ingangen van out
        return [this, a] { return connected(a, QStringLiteral("out.in")) || connected(a, QStringLiteral("out.in2")); };
    if (kind == QLatin1String("above")) {
        const double limit = r.at(2).toDouble();
        return [this, a, limit] { return knob(a) > limit; };
    }
    if (kind == QLatin1String("below")) {
        const double limit = r.at(2).toDouble();
        return [this, a, limit] { return knob(a) < limit; };
    }
    if (kind == QLatin1String("changed")) {
        const double amount = r.at(2).toDouble(0.1);
        return [this, a, amount] { return knobChanged(a, amount); };
    }
    if (kind == QLatin1String("changedCount")) { // minstens n van deze knoppen gedraaid
        const QStringList refs = toStringList(r.at(1));
        const int needed = r.at(2).toInt(1);
        const double amount = r.at(3).toDouble(0.1);
        return [this, refs, needed, amount] {
            int count = 0;
            for (const QString &ref : refs)
                count += knobChanged(ref, amount) ? 1 : 0;
            return count >= needed;
        };
    }
    if (kind == QLatin1String("all") || kind == QLatin1String("any")) {
        std::vector<std::function<bool()>> parts;
        for (int i = 1; i < r.size(); ++i)
            parts.push_back(makeCheck(r.at(i)));
        const bool all = kind == QLatin1String("all");
        return [parts, all] {
            for (const auto &part : parts)
                if (part() != all)
                    return !all; // all: één fout = fout; any: één goed = goed
            return all;
        };
    }
    if (kind == QLatin1String("not")) {
        const auto inner = makeCheck(r.at(1));
        return [inner] { return !inner(); };
    }
    return [] { return true; }; // geen regel ("always" of leeg): verder met de knop
}

QString Tutorial::moduleOf(const QString &ref) const
{
    const QString name = ref.section(QLatin1Char('.'), 0, 0);
    return m_ids.value(name, name);
}

QString Tutorial::portOf(const QString &ref)
{
    return ref.section(QLatin1Char('.'), 1);
}

bool Tutorial::connected(const QString &from, const QString &to) const
{
    return m_rack.hasCable(moduleOf(from), portOf(from), moduleOf(to), portOf(to));
}

double Tutorial::knob(const QString &ref) const
{
    return m_rack.knobValue(moduleOf(ref), portOf(ref));
}

bool Tutorial::knobChanged(const QString &ref, double amount) const
{
    return std::abs(knob(ref) - m_snapshot.value(ref, knob(ref))) > amount;
}

const Step &Tutorial::current() const
{
    static const Step empty;
    if (m_chapter < 0 || m_chapter >= static_cast<int>(m_chapters.size()))
        return empty;
    const auto &steps = m_chapters[static_cast<size_t>(m_chapter)].steps;
    return m_step >= 0 && m_step < static_cast<int>(steps.size()) ? steps[static_cast<size_t>(m_step)] : empty;
}

QStringList Tutorial::chapterNames() const
{
    QStringList names;
    for (const Chapter &c : m_chapters)
        names << c.name;
    return names;
}

int Tutorial::stepCount() const
{
    return m_chapters.empty() ? 0 : static_cast<int>(m_chapters[static_cast<size_t>(m_chapter)].steps.size());
}

bool Tutorial::taskVisible() const
{
    // bij een puzzel zie je de opdracht pas als je alle hints gebruikt hebt (of het al lukte)
    return !current().puzzle || m_done || m_hintsShown >= current().hints.size();
}

QStringList Tutorial::highlights() const
{
    QStringList ids;
    if (!m_active || !taskVisible())
        return ids;
    for (const QString &ref : current().highlight)
        ids << moduleOf(ref) + QLatin1Char('.') + portOf(ref);
    return ids;
}

void Tutorial::start()
{
    if (m_chapters.empty() || m_active)
        return;
    m_ownRack = m_rack.toJson();
    m_active = true;
    QSettings settings;
    const int chapter = std::clamp(settings.value(QStringLiteral("tutorial/chapter"), 0).toInt(), 0,
                                   static_cast<int>(m_chapters.size()) - 1);
    const int step = settings.value(QStringLiteral("tutorial/step"), 0).toInt();
    enterStep(chapter, std::clamp(step, 0, static_cast<int>(m_chapters[static_cast<size_t>(chapter)].steps.size()) - 1), true);
    m_checkTimer.start(kCheckIntervalMs);
}

void Tutorial::stop()
{
    if (!m_active)
        return;
    m_checkTimer.stop();
    m_active = false;
    try {
        m_rack.fromJson(m_ownRack);
    } catch (const PatchError &) {
        m_rack.clear(); // kan niet: het was een geldig rack, maar dan toch liever leeg dan half
    }
    emit changed();
}

void Tutorial::enterStep(int chapter, int step, bool loadPatch)
{
    const Chapter &c = m_chapters[static_cast<size_t>(chapter)];
    if (loadPatch) {
        m_ids = m_rack.fromJson(c.patch);
        // halverwege een hoofdstuk beginnen: de stappen ervoor klaarzetten (enkel hun setup)
        for (int i = 0; i < step; ++i)
            runSetup(c.steps[static_cast<size_t>(i)].setup);
    }
    m_chapter = chapter;
    m_step = step;
    runSetup(current().setup);

    // knopstanden onthouden, om "draai aan ..." te kunnen nakijken
    m_snapshot.clear();
    for (const auto &s : c.steps)
        for (const QString &ref : s.highlight)
            m_snapshot.insert(ref, knob(ref));

    m_hintsShown = 0;
    m_done = false;
    QSettings settings;
    settings.setValue(QStringLiteral("tutorial/chapter"), m_chapter);
    settings.setValue(QStringLiteral("tutorial/step"), m_step);
    emit changed();
}

void Tutorial::runSetup(const QJsonArray &actions)
{
    for (const QJsonValue &value : actions) {
        const QJsonArray action = value.toArray();
        const QString kind = action.at(0).toString();
        const QString a = action.at(1).toString();
        if (kind == QLatin1String("knob"))
            m_rack.setKnobFromCode(moduleOf(a), portOf(a), action.at(2).toDouble());
        else if (kind == QLatin1String("cable"))
            m_rack.connectPorts(moduleOf(a), portOf(a), moduleOf(action.at(2).toString()), portOf(action.at(2).toString()));
        else if (kind == QLatin1String("uncable"))
            m_rack.disconnectInput(moduleOf(a), portOf(a));
    }
}

void Tutorial::check()
{
    if (!m_active || m_done || !current().isDone || !current().isDone())
        return;
    m_done = true;
    emit stepDone();
    emit changed();

    // stappen zonder uitleg achteraf gaan vanzelf verder
    if (current().aha.isEmpty() && !current().last) {
        QTimer::singleShot(kAutoNextMs, this, [this, chapter = m_chapter, step = m_step] {
            if (m_active && m_chapter == chapter && m_step == step)
                next();
        });
    }
}

void Tutorial::next()
{
    if (!m_active || !m_done)
        return;
    if (current().last) {
        // diploma: de volgende keer begint de tutorial weer vooraan
        QSettings settings;
        settings.setValue(QStringLiteral("tutorial/chapter"), 0);
        settings.setValue(QStringLiteral("tutorial/step"), 0);
        stop();
        return;
    }
    if (m_step + 1 < stepCount())
        enterStep(m_chapter, m_step + 1, false);
    else
        enterStep(m_chapter + 1, 0, true);
}

void Tutorial::previous()
{
    if (!m_active)
        return;
    if (m_step > 0)
        enterStep(m_chapter, m_step - 1, true); // het hoofdstuk opnieuw klaarzetten tot die stap
    else if (m_chapter > 0)
        enterStep(m_chapter - 1, static_cast<int>(m_chapters[static_cast<size_t>(m_chapter - 1)].steps.size()) - 1, true);
}

void Tutorial::showHint()
{
    if (moreHints()) {
        ++m_hintsShown;
        emit changed();
    }
}

void Tutorial::goToChapter(int chapter)
{
    if (m_active && chapter >= 0 && chapter < static_cast<int>(m_chapters.size()))
        enterStep(chapter, 0, true);
}

} // namespace synth
