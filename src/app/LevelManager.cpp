#include "LevelManager.h"

#include "Persistence.h"

#include <QDirIterator>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QtConcurrent>

#include <algorithm>
#include <utility>

LevelManager::LevelManager(Persistence *persistence, QObject *parent)
    : QObject(parent), m_persistence(persistence) {
    connect(&m_watcher, &QFutureWatcher<std::vector<core::Level>>::finished, this, [this]() {
        m_levels = m_watcher.result();
        setLoading(false);
        emit levelsChanged();
    });
}

void LevelManager::setLoading(bool loading) {
    if (m_loading == loading)
        return;
    m_loading = loading;
    emit loadingChanged();
}

std::optional<core::Level> LevelManager::parseLevel(const QJsonObject &obj, QString *error) {
    auto fail = [&](const QString &msg) -> std::optional<core::Level> {
        if (error)
            *error = msg;
        return std::nullopt;
    };

    core::Level level;
    level.id = obj.value(QStringLiteral("id")).toString().toStdString();
    level.name = obj.value(QStringLiteral("name")).toString().toStdString();
    level.rows = obj.value(QStringLiteral("rows")).toInt(8);
    level.cols = obj.value(QStringLiteral("cols")).toInt(8);
    level.platforms = obj.value(QStringLiteral("platforms")).toInt(4);

    if (level.id.empty())
        return fail(QStringLiteral("level is missing an id"));

    const QJsonArray buses = obj.value(QStringLiteral("buses")).toArray();
    for (const QJsonValue &v : buses) {
        const QJsonObject b = v.toObject();
        core::Bus bus;
        bus.id = b.value(QStringLiteral("id")).toInt(-1);
        bus.color = core::colorFromString(
            b.value(QStringLiteral("color")).toString().toStdString());
        bus.capacity = b.value(QStringLiteral("capacity")).toInt(4);
        bus.direction = core::directionFromString(
            b.value(QStringLiteral("direction")).toString().toStdString());
        bus.row = b.value(QStringLiteral("row")).toInt(0);
        bus.col = b.value(QStringLiteral("col")).toInt(0);
        level.buses.push_back(bus);
    }

    const QJsonArray queue = obj.value(QStringLiteral("queue")).toArray();
    for (const QJsonValue &v : queue)
        level.queue.push_back(core::colorFromString(v.toString().toStdString()));

    std::string err;
    if (!level.validate(&err))
        return fail(QString::fromStdString(err));

    return level;
}

std::vector<core::Level> LevelManager::loadFromResources(QStringList *errors) {
    std::vector<core::Level> levels;

    QStringList files;
    QDirIterator it(QStringLiteral(":/levels"), {QStringLiteral("*.json")}, QDir::Files);
    while (it.hasNext())
        files << it.next();
    files.sort();

    for (const QString &path : std::as_const(files)) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            if (errors)
                *errors << QStringLiteral("cannot open %1").arg(path);
            continue;
        }
        QJsonParseError perr{};
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &perr);
        if (perr.error != QJsonParseError::NoError || !doc.isObject()) {
            if (errors)
                *errors << QStringLiteral("invalid JSON in %1: %2").arg(path, perr.errorString());
            continue;
        }
        QString lerr;
        if (auto level = parseLevel(doc.object(), &lerr)) {
            levels.push_back(*level);
        } else if (errors) {
            *errors << QStringLiteral("%1: %2").arg(path, lerr);
        }
    }

    std::sort(levels.begin(), levels.end(),
              [](const core::Level &a, const core::Level &b) { return a.id < b.id; });
    return levels;
}

void LevelManager::loadAsync() {
    if (m_loading)
        return;
    setLoading(true);
    auto future = QtConcurrent::run([]() {
        QStringList errors;
        return loadFromResources(&errors);
    });
    m_watcher.setFuture(future);
}

QVariantList LevelManager::levels() const {
    QVariantList list;
    for (std::size_t i = 0; i < m_levels.size(); ++i) {
        const core::Level &level = m_levels[i];
        const QString id = QString::fromStdString(level.id);
        Persistence::Record rec = m_persistence ? m_persistence->record(id) : Persistence::Record{};

        QVariantMap m;
        m.insert(QStringLiteral("index"), static_cast<int>(i));
        m.insert(QStringLiteral("id"), id);
        m.insert(QStringLiteral("name"), QString::fromStdString(level.name));
        m.insert(QStringLiteral("rows"), level.rows);
        m.insert(QStringLiteral("cols"), level.cols);
        m.insert(QStringLiteral("busCount"), static_cast<int>(level.buses.size()));
        m.insert(QStringLiteral("platforms"), level.platforms);
        m.insert(QStringLiteral("completed"), rec.completed);
        m.insert(QStringLiteral("bestMoves"), rec.bestMoves);
        m.insert(QStringLiteral("bestTimeMs"), static_cast<double>(rec.bestTimeMs));
        m.insert(QStringLiteral("bestScore"), rec.bestScore);
        list.append(m);
    }
    return list;
}

void LevelManager::resetProgress() {
    if (m_persistence)
        m_persistence->resetAll();
    refresh();
}

void LevelManager::refresh() {
    emit levelsChanged();
}

std::optional<core::Level> LevelManager::levelAt(int index) const {
    if (index < 0 || index >= static_cast<int>(m_levels.size()))
        return std::nullopt;
    return m_levels[static_cast<std::size_t>(index)];
}
