#include "PatchFile.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <fstream>
#include <iterator>

namespace synth {

namespace {
std::string displayName(const std::filesystem::path &path)
{
    return path.filename().u8string(); // C++17: UTF-8 in een std::string
}
} // namespace

// Vereiste 47: 47. useful usage of (modern) file-I/O
// "Een patch die je gebouwd hebt, wil je later terug kunnen openen. We schrijven ze met
// std::ofstream naar een std::filesystem::path (werkt met spaties en accenten in de map,
// ook op Windows) en lezen ze terug met std::ifstream. Eerst wordt naar een tijdelijk
// bestand geschreven en dat daarna met std::filesystem::rename over het oude gezet: valt de
// app halverwege uit, dan blijft de vorige versie van de patch heel."
void PatchFile::save(const QJsonObject &patch, const std::filesystem::path &path)
{
    QJsonObject document = patch;
    document.insert(QStringLiteral("format"), QString::fromLatin1(kFormat));
    document.insert(QStringLiteral("version"), kVersion);
    const QByteArray json = QJsonDocument(document).toJson(QJsonDocument::Indented);

    std::filesystem::path temporary = path;
    temporary += ".tmp";
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        if (!out)
            throw PatchError("Kan " + displayName(path) + " niet schrijven (map bestaat niet of is alleen-lezen).");
        out.write(json.constData(), json.size());
        if (!out)
            throw PatchError("Schrijven van " + displayName(path) + " mislukt (schijf vol?).");
    } // het bestand sluit hier (RAII), vóór de rename

    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::filesystem::remove(temporary, error);
        throw PatchError("Kan " + displayName(path) + " niet vervangen: " + error.message());
    }
}

QJsonObject PatchFile::load(const std::filesystem::path &path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in)
        throw PatchError("Kan " + displayName(path) + " niet openen.");
    const std::string bytes{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(QByteArray::fromStdString(bytes), &parseError);
    if (parseError.error != QJsonParseError::NoError)
        throw PatchError(displayName(path) + " is geen geldig JSON-bestand: " + parseError.errorString().toStdString());

    const QJsonObject patch = document.object();
    if (patch.value(QStringLiteral("format")).toString() != QLatin1String(kFormat))
        throw PatchError(displayName(path) + " is geen patch van Modular Synth.");
    if (patch.value(QStringLiteral("version")).toInt() > kVersion)
        throw PatchError(displayName(path) + " komt van een nieuwere versie van de app.");
    return patch;
}

} // namespace synth
