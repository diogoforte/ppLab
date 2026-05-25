#pragma once

#include "core/Bus.h"

#include <QAbstractListModel>
#include <vector>

// Exposes the buses currently on the board to QML. A bus's grid position never
// changes while it is parked (Park Out buses either stay put or drive off), so
// the model only ever needs row insert/remove plus an "exiting" flag toggle to
// trigger the drive-away animation in the delegate.
class BusModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        BusIdRole = Qt::UserRole + 1,
        ColorRole,
        CapacityRole,
        DirectionRole,
        RowRole,
        ColRole,
        LengthRole,
        HorizontalRole,
        ExitingRole,
        HintRole
    };

    explicit BusModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setBuses(const std::vector<core::Bus> &buses);
    void removeBusById(int id);
    void setExiting(int id, bool exiting);
    void setHint(int id);

private:
    struct Item {
        core::Bus bus;
        bool exiting = false;
        bool hint = false;
    };
    int indexOfId(int id) const;

    std::vector<Item> m_items;
};
