#include "PatchLibrary.h"

#include "PatchFile.h"
#include "RackModel.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <algorithm>

namespace synth {

namespace {
constexpr const char *kExtension = ".patch.json";

std::filesystem::path toPath(const QString &path)
{
    // Windows werkt met wchar_t, de rest met UTF-8: zo gaan accenten in de map niet verloren
#ifdef _WIN32
    return std::filesystem::path(path.toStdWString());
#else
    return std::filesystem::path(path.toStdString());
#endif
}

// een naam die de gebruiker typt, als veilige bestandsnaam (geen / \ : * ? enz.)
QString safeName(const QString &name)
{
    QString safe;
    for (const QChar c : name.trimmed())
        safe += (c.isLetterOrNumber() || c == ' ' || c == '-' || c == '_') ? c : QChar('_');
    return safe.left(60);
}
} // namespace

PatchLibrary::PatchLibrary(RackModel &rack, QObject *parent)
    : QObject(parent), m_rack(rack)
{
    m_folder = toPath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)) / "patches";
    loadPresetList();
    refreshUserPatches();
}

void PatchLibrary::loadPresetList()
{
    // de voorbeelden staan op naam gesorteerd (01-..., 02-...), de echte naam staat in het bestand
    const QStringList files = QDir(QStringLiteral(":/patches")).entryList({QStringLiteral("*.patch.json")}, QDir::Files, QDir::Name);
    for (const QString &file : files) {
        const QString resource = QStringLiteral(":/patches/") + file;
        QFile in(resource);
        if (!in.open(QIODevice::ReadOnly))
            continue;
        try {
            const QJsonObject patch = PatchFile::parse(in.readAll(), file.toStdString());
            m_presets.push_back({patch.value(QStringLiteral("name")).toString(file),
                                 patch.value(QStringLiteral("description")).toString(), resource});
        } catch (const PatchError &) {
            continue; // een kapot voorbeeld laten we weg, de rest blijft bruikbaar
        }
    }
}

QVariantList PatchLibrary::presets() const
{
    QVariantList list;
    for (const Preset &preset : m_presets)
        list << QVariantMap{{"name", preset.name}, {"description", preset.description}};
    return list;
}

void PatchLibrary::refreshUserPatches()
{
    QStringList names;
    std::error_code error;
    for (const auto &entry : std::filesystem::directory_iterator(m_folder, error)) {
        const std::string file = entry.path().filename().u8string();
        const std::string extension = kExtension;
        if (entry.is_regular_file() && file.size() > extension.size()
            && file.compare(file.size() - extension.size(), extension.size(), extension) == 0)
            names << QString::fromStdString(file.substr(0, file.size() - extension.size()));
    }
    // (bestaat de map nog niet, dan is 'error' gezet en de lijst gewoon leeg)
    std::sort(names.begin(), names.end(), [](const QString &a, const QString &b) {
        return QString::localeAwareCompare(a, b) < 0;
    });
    if (names != m_userPatches) {
        m_userPatches = names;
        emit userPatchesChanged();
    }
}

std::filesystem::path PatchLibrary::fileFor(const QString &name) const
{
    return m_folder / toPath(safeName(name) + QLatin1String(kExtension));
}

bool PatchLibrary::loadPreset(int index)
{
    if (index < 0 || index >= static_cast<int>(m_presets.size()))
        return false;
    const Preset &preset = m_presets[static_cast<size_t>(index)];
    QFile in(preset.resource);
    try {
        if (!in.open(QIODevice::ReadOnly))
            throw PatchError("Voorbeeld " + preset.name.toStdString() + " ontbreekt in de app.");
        m_rack.fromJson(PatchFile::parse(in.readAll(), preset.name.toStdString()));
    } catch (const PatchError &e) {
        emit errorOccurred(QString::fromUtf8(e.what()));
        return false;
    }
    setCurrent(preset.name);
    return true;
}

bool PatchLibrary::loadUserPatch(const QString &name)
{
    try {
        // eerst het hele bestand lezen en controleren: bij een fout blijft het huidige rack staan
        m_rack.fromJson(PatchFile::load(fileFor(name)));
    } catch (const PatchError &e) {
        emit errorOccurred(QString::fromUtf8(e.what()));
        return false;
    }
    setCurrent(safeName(name));
    emit notice(tr("geladen: %1").arg(safeName(name)));
    return true;
}

bool PatchLibrary::saveUserPatch(const QString &name)
{
    const QString safe = safeName(name);
    if (safe.isEmpty()) {
        emit errorOccurred(tr("Geef de patch eerst een naam."));
        return false;
    }
    try {
        std::error_code error;
        std::filesystem::create_directories(m_folder, error);
        if (error)
            throw PatchError("Kan de map voor patches niet maken: " + error.message());
        QJsonObject patch = m_rack.toJson();
        patch.insert(QStringLiteral("name"), safe);
        PatchFile::save(patch, fileFor(safe));
    } catch (const PatchError &e) {
        emit errorOccurred(QString::fromUtf8(e.what()));
        return false;
    }
    refreshUserPatches();
    setCurrent(safe);
    emit notice(tr("opgeslagen: %1").arg(safe));
    return true;
}

void PatchLibrary::removeUserPatch(const QString &name)
{
    std::error_code error;
    if (!std::filesystem::remove(fileFor(name), error) || error) {
        emit errorOccurred(tr("Kan %1 niet verwijderen.").arg(name));
        return;
    }
    refreshUserPatches();
    emit notice(tr("verwijderd: %1").arg(name));
}

void PatchLibrary::clearCurrent()
{
    setCurrent(QString());
}

void PatchLibrary::setCurrent(const QString &name)
{
    if (m_current == name)
        return;
    m_current = name;
    emit currentChanged();
}

} // namespace synth
