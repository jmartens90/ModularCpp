#include "RackModel.h"

#include "PatchFile.h"
#include "synth/ModuleFactory.h"

#include <QHash>
#include <QJsonArray>
#include <QMap>
#include <algorithm>
#include <QVariantMap>

namespace synth {

namespace {

struct PanelInfo
{
    const char *title;
    const char *color;
    int width; // HP
};

// hoe elke soort module eruitziet (zoals op de website)
const QHash<QString, PanelInfo> &panels()
{
    static const QHash<QString, PanelInfo> table = {
        {"vco", {"vco", "#2f6fd6", 8}},
        {"sine", {"sinus", "#2f6fd6", 6}},
        {"lfo", {"lfo", "#e86fa0", 4}},
        {"noise", {"noise", "#888888", 4}},
        {"vcf", {"vcf", "#12a05a", 8}},
        {"vca", {"vca", "#f2b632", 4}},
        {"env", {"env", "#8b5cf6", 6}},
        {"seq", {"baby 8", "#e0452b", 14}},
        {"clock", {"clock", "#e0452b", 6}},
        {"midi", {"midi in", "#8b5cf6", 6}},
        {"mix", {"mix", "#555555", 4}},
        {"sh", {"s&h", "#12a05a", 4}},
        {"dly", {"delay", "#2f6fd6", 6}},
        {"out", {"out", "#111111", 4}},
    };
    return table;
}

const QStringList kCableColors = {"#e0452b", "#2f6fd6", "#12a05a", "#f2b632", "#e86fa0", "#8b5cf6"};

} // namespace

RackModel::RackModel(Rack &rack, QObject *parent)
    : QAbstractListModel(parent), m_rack(rack)
{
}

int RackModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_placements.size());
}

QVariant RackModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount())
        return {};
    const Placement &p = m_placements[static_cast<size_t>(index.row())];
    const Module *module = m_rack.module(p.id);
    if (!module)
        return {};

    switch (role) {
    case IdRole: return p.id;
    case TypeRole: return p.type;
    case TitleRole: return titleOf(p.type);
    case ColorRole: return colorOf(p.type);
    case WidthRole: return widthOf(p.type);
    case RowRole: return p.row;
    case PositionRole: return p.position;
    case KnobsRole: return knobsOf(p.id);
    case InputsRole: {
        QStringList ids;
        for (const auto &port : module->inputs())
            ids << port->id();
        return ids;
    }
    case OutputsRole: {
        QStringList ids;
        for (const auto &port : module->outputs())
            ids << port->id();
        return ids;
    }
    default: return {};
    }
}

QHash<int, QByteArray> RackModel::roleNames() const
{
    return {
        {IdRole, "moduleId"}, {TypeRole, "type"}, {TitleRole, "title"}, {ColorRole, "panelColor"},
        {WidthRole, "hp"}, {RowRole, "row"}, {PositionRole, "position"}, {KnobsRole, "knobs"},
        {InputsRole, "inputs"}, {OutputsRole, "outputs"},
    };
}

QVariantList RackModel::knobsOf(const QString &id) const
{
    QVariantList list;
    Module *module = m_rack.module(id);
    if (!module)
        return list;
    for (const auto &param : module->params()) {
        const float range = param->maximum() - param->minimum();
        list << QVariantMap{
            {"id", param->id()},
            // het scherm werkt altijd met 0..1, het model rekent om naar het echte bereik
            {"value", range > 0.0f ? (param->value() - param->minimum()) / range : 0.0f},
            {"toggle", param->isToggle()},
        };
    }
    return list;
}

QVariantList RackModel::cables() const
{
    QVariantList list;
    for (const Cable &c : m_rack.cables()) {
        // kleur volgt uit de kabel zelf, zodat ze niet verspringt als een andere kabel verdwijnt
        const QString key = c.fromModule->id() + c.from->id() + c.toModule->id() + c.to->id();
        list << QVariantMap{
            {"from", c.fromModule->id()}, {"output", c.from->id()},
            {"to", c.toModule->id()}, {"input", c.to->id()},
            {"color", kCableColors[static_cast<int>(qHash(key) % kCableColors.size())]},
        };
    }
    return list;
}

QStringList RackModel::moduleTypes() const
{
    return ModuleFactory::types();
}

QString RackModel::titleOf(const QString &type) const
{
    const auto it = panels().find(type);
    return it != panels().end() ? QString::fromUtf8(it->title) : type;
}

QString RackModel::colorOf(const QString &type) const
{
    const auto it = panels().find(type);
    return it != panels().end() ? QString::fromUtf8(it->color) : QStringLiteral("#555555");
}

int RackModel::widthOf(const QString &type) const
{
    const auto it = panels().find(type);
    return it != panels().end() ? it->width : 6;
}

bool RackModel::fits(int row, int position, int width, const QString &ignoreId) const
{
    if (row < 0 || row >= kRows || position < 0 || position + width > kRowWidth)
        return false;
    for (const Placement &p : m_placements) {
        if (p.id == ignoreId || p.row != row)
            continue;
        const int otherWidth = widthOf(p.type);
        if (position < p.position + otherWidth && p.position < position + width)
            return false; // overlapt
    }
    return true;
}

QString RackModel::nextId(const QString &type) const
{
    for (int n = 1;; ++n) {
        const QString id = type + QString::number(n);
        if (indexOf(id) < 0)
            return id;
    }
}

int RackModel::indexOf(const QString &id) const
{
    for (size_t i = 0; i < m_placements.size(); ++i)
        if (m_placements[i].id == id)
            return static_cast<int>(i);
    return -1;
}

QString RackModel::addModule(const QString &type)
{
    const int width = widthOf(type);
    for (int row = 0; row < kRows; ++row)
        for (int position = 0; position + width <= kRowWidth; ++position)
            if (fits(row, position, width, QString()))
                return addModuleAt(type, row, position);
    return QString(); // rack vol
}

QString RackModel::addModuleAt(const QString &type, int row, int position)
{
    if (!ModuleFactory::exists(type) || !fits(row, position, widthOf(type), QString()))
        return QString();

    const int index = rowCount();
    beginInsertRows(QModelIndex(), index, index);
    const QString id = createModule(type, row, position);
    endInsertRows();
    return id;
}

QString RackModel::createModule(const QString &type, int row, int position)
{
    const QString id = nextId(type);
    m_rack.addModule(ModuleFactory::create(type, id, m_rack.sampleRate(), m_rack.blockSize()));
    m_placements.push_back({id, type, row, position});
    return id;
}

void RackModel::clear()
{
    beginResetModel();
    for (const Placement &p : m_placements)
        m_rack.removeModule(m_rack.module(p.id)); // haalt ook de kabels weg
    m_placements.clear();
    endResetModel();
    emit cablesChanged();
}

QJsonObject RackModel::toJson() const
{
    QJsonArray modules;
    for (const Placement &p : m_placements) {
        const Module *module = m_rack.module(p.id);
        if (!module)
            continue;
        QJsonObject params;
        for (const auto &param : module->params())
            params.insert(param->id(), param->value()); // echte waarde, niet 0..1
        modules.append(QJsonObject{
            {"id", p.id}, {"type", p.type}, {"row", p.row}, {"position", p.position}, {"params", params},
        });
    }

    QJsonArray cables;
    for (const Cable &c : m_rack.cables())
        cables.append(QJsonObject{
            {"from", c.fromModule->id()}, {"output", c.from->id()},
            {"to", c.toModule->id()}, {"input", c.to->id()},
        });

    return QJsonObject{{"modules", modules}, {"cables", cables}};
}

QMap<QString, QString> RackModel::fromJson(const QJsonObject &patch)
{
    if (!patch.value(QStringLiteral("modules")).isArray())
        throw PatchError("Er staan geen modules in deze patch.");

    // één reset voor het hele rack: het scherm tekent alles in één keer opnieuw
    beginResetModel();
    for (const Placement &p : m_placements)
        m_rack.removeModule(m_rack.module(p.id));
    m_placements.clear();

    // de ids in het bestand kunnen anders uitvallen dan de nieuwe (bv. met de hand aangepast)
    QMap<QString, QString> newIds;
    for (const QJsonValue &value : patch.value(QStringLiteral("modules")).toArray()) {
        const QJsonObject saved = value.toObject();
        const QString type = saved.value(QStringLiteral("type")).toString();
        const int row = saved.value(QStringLiteral("row")).toInt(-1);
        const int position = saved.value(QStringLiteral("position")).toInt(-1);
        if (!ModuleFactory::exists(type) || !fits(row, position, widthOf(type), QString()))
            continue; // onbekende soort of geen plaats meer: overslaan, de rest laden

        const QString id = createModule(type, row, position);
        newIds.insert(saved.value(QStringLiteral("id")).toString(), id);

        Module *module = m_rack.module(id);
        const QJsonObject params = saved.value(QStringLiteral("params")).toObject();
        for (auto it = params.begin(); it != params.end(); ++it)
            if (Param *param = module->param(it.key()))
                param->setValue(static_cast<float>(it.value().toDouble(param->value()))); // setValue begrenst
    }
    endResetModel();

    for (const QJsonValue &value : patch.value(QStringLiteral("cables")).toArray()) {
        const QJsonObject cable = value.toObject();
        Module *from = m_rack.module(newIds.value(cable.value(QStringLiteral("from")).toString()));
        Module *to = m_rack.module(newIds.value(cable.value(QStringLiteral("to")).toString()));
        if (from && to) // de rack controleert zelf of de jacks bestaan
            m_rack.connect(from, cable.value(QStringLiteral("output")).toString(),
                           to, cable.value(QStringLiteral("input")).toString());
    }
    emit cablesChanged();
    return newIds;
}

double RackModel::knobValue(const QString &id, const QString &param) const
{
    const Module *module = m_rack.module(id);
    if (!module)
        return 0.0;
    for (const auto &p : module->params()) {
        if (p->id() != param)
            continue;
        const float range = p->maximum() - p->minimum();
        return range > 0.0f ? (p->value() - p->minimum()) / range : 0.0;
    }
    return 0.0;
}

void RackModel::setKnobFromCode(const QString &id, const QString &param, double value)
{
    setKnob(id, param, value);
    // hier wel dataChanged: niemand sleept aan de knop, het scherm moet de nieuwe stand tonen
    const int row = indexOf(id);
    if (row >= 0)
        emit dataChanged(index(row), index(row), {KnobsRole});
}

bool RackModel::hasCable(const QString &fromId, const QString &output, const QString &toId, const QString &input) const
{
    return std::any_of(m_rack.cables().begin(), m_rack.cables().end(), [&](const Cable &c) {
        return c.fromModule->id() == fromId && c.from->id() == output && c.toModule->id() == toId && c.to->id() == input;
    });
}

void RackModel::removeModule(const QString &id)
{
    const int index = indexOf(id);
    if (index < 0)
        return;
    beginRemoveRows(QModelIndex(), index, index);
    m_rack.removeModule(m_rack.module(id)); // haalt ook zijn kabels weg
    m_placements.erase(m_placements.begin() + index);
    endRemoveRows();
    emit cablesChanged();
}

bool RackModel::moveModule(const QString &id, int row, int position)
{
    const int index = indexOf(id);
    if (index < 0)
        return false;
    Placement &p = m_placements[static_cast<size_t>(index)];
    if (!fits(row, position, widthOf(p.type), id)) {
        emit dataChanged(this->index(index), this->index(index), {RowRole, PositionRole}); // terug naar de oude plaats
        return false;
    }
    p.row = row;
    p.position = position;
    emit dataChanged(this->index(index), this->index(index), {RowRole, PositionRole});
    emit cablesChanged(); // de kabels moeten mee
    return true;
}

void RackModel::setKnob(const QString &id, const QString &param, double value)
{
    Module *module = m_rack.module(id);
    Param *p = module ? module->param(param) : nullptr;
    if (!p)
        return;
    p->setValue(p->minimum() + static_cast<float>(value) * (p->maximum() - p->minimum()));
    // geen dataChanged: de knop op het scherm toont zijn eigen stand al. Een dataChanged zou
    // alle knoppen van de module opnieuw aanmaken, midden in het slepen.
}

void RackModel::disconnectOutput(const QString &id, const QString &output)
{
    m_rack.disconnectOutput(m_rack.module(id), output);
    emit cablesChanged();
}

bool RackModel::isInput(const QString &id, const QString &port) const
{
    Module *module = m_rack.module(id);
    return module && module->input(port);
}

bool RackModel::connectPorts(const QString &moduleA, const QString &portA,
                             const QString &moduleB, const QString &portB)
{
    const bool aIsInput = isInput(moduleA, portA);
    if (aIsInput == isInput(moduleB, portB))
        return false; // twee ingangen of twee uitgangen: geen geldige kabel

    const QString &fromId = aIsInput ? moduleB : moduleA;
    const QString &output = aIsInput ? portB : portA;
    const QString &toId = aIsInput ? moduleA : moduleB;
    const QString &input = aIsInput ? portA : portB;

    for (const Cable &c : m_rack.cables())
        if (c.fromModule->id() == fromId && c.from->id() == output && c.toModule->id() == toId && c.to->id() == input)
            return false; // bestaat al

    const bool ok = m_rack.connect(m_rack.module(fromId), output, m_rack.module(toId), input);
    if (ok)
        emit cablesChanged();
    return ok;
}

void RackModel::disconnectInput(const QString &id, const QString &input)
{
    m_rack.disconnect(m_rack.module(id), input);
    emit cablesChanged();
}

} // namespace synth
