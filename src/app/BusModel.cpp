#include "BusModel.h"

BusModel::BusModel(QObject *parent) : QAbstractListModel(parent) {}

int BusModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid())
        return 0;
    return static_cast<int>(m_items.size());
}

QVariant BusModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(m_items.size()))
        return {};

    const Item &item = m_items[static_cast<std::size_t>(index.row())];
    const core::Bus &bus = item.bus;
    switch (role) {
    case BusIdRole:      return bus.id;
    case ColorRole:      return QString::fromLatin1(core::toString(bus.color));
    case CapacityRole:   return bus.capacity;
    case DirectionRole:  return QString::fromLatin1(core::toString(bus.direction));
    case RowRole:        return bus.row;
    case ColRole:        return bus.col;
    case LengthRole:     return bus.length();
    case HorizontalRole: return bus.horizontal();
    case ExitingRole:    return item.exiting;
    case HintRole:       return item.hint;
    }
    return {};
}

QHash<int, QByteArray> BusModel::roleNames() const {
    return {
        {BusIdRole, "busId"},
        {ColorRole, "colorName"},
        {CapacityRole, "capacity"},
        {DirectionRole, "directionName"},
        {RowRole, "row"},
        {ColRole, "col"},
        {LengthRole, "length"},
        {HorizontalRole, "horizontal"},
        {ExitingRole, "exiting"},
        {HintRole, "hint"},
    };
}

int BusModel::indexOfId(int id) const {
    for (std::size_t i = 0; i < m_items.size(); ++i) {
        if (m_items[i].bus.id == id)
            return static_cast<int>(i);
    }
    return -1;
}

void BusModel::setBuses(const std::vector<core::Bus> &buses) {
    beginResetModel();
    m_items.clear();
    m_items.reserve(buses.size());
    for (const core::Bus &b : buses)
        m_items.push_back(Item{b, false, false});
    endResetModel();
}

void BusModel::removeBusById(int id) {
    const int idx = indexOfId(id);
    if (idx < 0)
        return;
    beginRemoveRows(QModelIndex(), idx, idx);
    m_items.erase(m_items.begin() + idx);
    endRemoveRows();
}

void BusModel::setExiting(int id, bool exiting) {
    const int idx = indexOfId(id);
    if (idx < 0)
        return;
    m_items[static_cast<std::size_t>(idx)].exiting = exiting;
    const QModelIndex mi = index(idx);
    emit dataChanged(mi, mi, {ExitingRole});
}

void BusModel::setHint(int id) {
    for (std::size_t i = 0; i < m_items.size(); ++i) {
        const bool shouldHint = (m_items[i].bus.id == id);
        if (m_items[i].hint != shouldHint) {
            m_items[i].hint = shouldHint;
            const QModelIndex mi = index(static_cast<int>(i));
            emit dataChanged(mi, mi, {HintRole});
        }
    }
}
