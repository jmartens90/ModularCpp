#ifndef SYNTH_RACKMODEL_H
#define SYNTH_RACKMODEL_H

#include "synth/Rack.h"

#include <QAbstractListModel>
#include <QJsonObject>
#include <QMap>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace synth {

// Geeft het rack door aan het QML-scherm: één rij per module (soort, titel, kleur, plaats,
// knoppen en jacks) plus een lijst met kabels. Het scherm roept de Q_INVOKABLE-functies op
// om modules toe te voegen, te verplaatsen, knoppen te draaien en kabels te leggen.
// De plaats van een module (rij en HP) is enkel iets van het scherm en staat dus hier,
// niet in de synth-kern.
class RackModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("RackModel komt van SynthController.rack")

    Q_PROPERTY(QVariantList cables READ cables NOTIFY cablesChanged)
    Q_PROPERTY(QStringList moduleTypes READ moduleTypes CONSTANT)
    Q_PROPERTY(int rows READ rows CONSTANT)
    Q_PROPERTY(int rowWidth READ rowWidth CONSTANT)

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        TypeRole,
        TitleRole,
        ColorRole,
        WidthRole,   // breedte in HP
        RowRole,
        PositionRole, // linkerkant in HP
        KnobsRole,
        InputsRole,
        OutputsRole,
    };

    explicit RackModel(Rack &rack, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QVariantList cables() const;
    QStringList moduleTypes() const;
    int rows() const { return kRows; }
    int rowWidth() const { return kRowWidth; }

    // een nieuwe module op de eerste vrije plaats; geeft de id terug, of "" als het rack vol is
    Q_INVOKABLE QString addModule(const QString &type);
    // op een vaste plaats (voor de demo-patch en later het laden van een patch)
    QString addModuleAt(const QString &type, int row, int position);
    Q_INVOKABLE void removeModule(const QString &id);
    // alle modules en kabels weg: een leeg rack
    Q_INVOKABLE void clear();
    Q_INVOKABLE bool moveModule(const QString &id, int row, int position);
    Q_INVOKABLE void setKnob(const QString &id, const QString &param, double value);
    // de volgorde mag ook omgekeerd zijn (ingang → uitgang): het model draait ze om
    Q_INVOKABLE bool connectPorts(const QString &moduleA, const QString &portA,
                                  const QString &moduleB, const QString &portB);
    Q_INVOKABLE void disconnectInput(const QString &id, const QString &input);
    Q_INVOKABLE void disconnectOutput(const QString &id, const QString &output);
    Q_INVOKABLE bool isInput(const QString &id, const QString &port) const;

    Q_INVOKABLE QString titleOf(const QString &type) const;
    Q_INVOKABLE QString colorOf(const QString &type) const;
    Q_INVOKABLE int widthOf(const QString &type) const;

    // de hele patch (modules met plaats en knoppen, kabels) als JSON, en terug.
    // fromJson vervangt het huidige rack; gooit PatchError als er geen modules-lijst in staat.
    // Geeft terug welke id uit het bestand welke nieuwe id kreeg (de tutorial gebruikt dat).
    QJsonObject toJson() const;
    QMap<QString, QString> fromJson(const QJsonObject &patch);

    // voor de tutorial: knopstand (0..1) lezen en zetten vanuit de code (het scherm volgt),
    // en nagaan of een kabel bestaat
    double knobValue(const QString &id, const QString &param) const;
    void setKnobFromCode(const QString &id, const QString &param, double value);
    bool hasCable(const QString &fromId, const QString &output, const QString &toId, const QString &input) const;

signals:
    void cablesChanged();

private:
    struct Placement
    {
        QString id;
        QString type;
        int row;
        int position;
    };

    static constexpr int kRows = 2;
    static constexpr int kRowWidth = 84; // HP per rij, zoals een gewone Eurorack-kast

    // maakt de module zonder het scherm te verwittigen (dat doen addModuleAt en fromJson)
    QString createModule(const QString &type, int row, int position);
    bool fits(int row, int position, int width, const QString &ignoreId) const;
    QString nextId(const QString &type) const;
    int indexOf(const QString &id) const;
    QVariantList knobsOf(const QString &id) const;

    Rack &m_rack;
    std::vector<Placement> m_placements; // zelfde volgorde als de rijen van het model
};

} // namespace synth

#endif // SYNTH_RACKMODEL_H
