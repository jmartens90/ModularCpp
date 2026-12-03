#ifndef SYNTH_PATCHFILE_H
#define SYNTH_PATCHFILE_H

#include <QByteArray>
#include <QJsonObject>
#include <filesystem>
#include <stdexcept>
#include <string>

namespace synth {

// Fout bij het opslaan of laden van een patch (bestand niet te openen, geen geldige JSON,
// geen patch van deze app). what() is een zin die het scherm zo kan tonen.
class PatchError : public std::runtime_error
{
public:
    explicit PatchError(const std::string &message)
        : std::runtime_error(message)
    {
    }
};

// Schrijft en leest een patch als JSON-bestand (*.patch.json). Wat er in de patch staat
// (modules, plaatsen, knoppen, kabels) maakt RackModel::toJson(); deze klasse zorgt enkel
// voor het bestand zelf en controleert of het wel een patch is.
class PatchFile
{
public:
    static constexpr const char *kFormat = "modular-synth-patch";
    static constexpr int kVersion = 1;

    // gooien PatchError als het niet lukt
    static void save(const QJsonObject &patch, const std::filesystem::path &path);
    static QJsonObject load(const std::filesystem::path &path);
    // controleert de inhoud van een patch (ook voor de ingebouwde voorbeelden uit de resources);
    // 'name' komt in de foutmelding
    static QJsonObject parse(const QByteArray &json, const std::string &name);
};

} // namespace synth

#endif // SYNTH_PATCHFILE_H
