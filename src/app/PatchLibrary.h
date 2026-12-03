#ifndef SYNTH_PATCHLIBRARY_H
#define SYNTH_PATCHLIBRARY_H

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <filesystem>

namespace synth {

class RackModel;

// De patches binnen de app, zonder bestandsvenster:
//  - voorbeelden: meegeleverd in de app (map patches/ in de broncode, als Qt-resource), alleen-lezen
//  - mijn patches: wat de gebruiker zelf opslaat, in de datamap van de app
//    (Windows: %APPDATA%/ModularSynth/patches, Android: de privé-map van de app)
class PatchLibrary : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("PatchLibrary komt van SynthController.patches")

    // elk voorbeeld als {name, description}
    Q_PROPERTY(QVariantList presets READ presets CONSTANT)
    Q_PROPERTY(QStringList userPatches READ userPatches NOTIFY userPatchesChanged)
    // naam van de laatst geladen of opgeslagen patch (leeg na 'nieuw')
    Q_PROPERTY(QString current READ current NOTIFY currentChanged)

public:
    PatchLibrary(RackModel &rack, QObject *parent = nullptr);

    QVariantList presets() const;
    const QStringList &userPatches() const { return m_userPatches; }
    const QString &current() const { return m_current; }

    Q_INVOKABLE bool loadPreset(int index);
    Q_INVOKABLE bool loadUserPatch(const QString &name);
    Q_INVOKABLE bool saveUserPatch(const QString &name);
    Q_INVOKABLE void removeUserPatch(const QString &name);
    void clearCurrent();

signals:
    void userPatchesChanged();
    void currentChanged();
    void errorOccurred(const QString &message);
    void notice(const QString &text);

private:
    struct Preset
    {
        QString name;
        QString description;
        QString resource; // bv. ":/patches/01-demo.patch.json"
    };

    void loadPresetList();
    void refreshUserPatches();
    std::filesystem::path fileFor(const QString &name) const;
    void setCurrent(const QString &name);

    RackModel &m_rack;
    std::filesystem::path m_folder;
    std::vector<Preset> m_presets;
    QStringList m_userPatches;
    QString m_current;
};

} // namespace synth

#endif // SYNTH_PATCHLIBRARY_H
