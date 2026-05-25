#include "Persistence.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

Persistence::Persistence(QObject *parent) : QObject(parent) {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    m_filePath = dir + QStringLiteral("/progress.json");
}

void Persistence::load() {
    m_records.clear();

    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return;

    const QJsonObject levels = doc.object().value(QStringLiteral("levels")).toObject();
    for (auto it = levels.constBegin(); it != levels.constEnd(); ++it) {
        const QJsonObject o = it.value().toObject();
        Record r;
        r.completed = o.value(QStringLiteral("completed")).toBool();
        r.bestMoves = o.value(QStringLiteral("bestMoves")).toInt();
        r.bestTimeMs = static_cast<long long>(o.value(QStringLiteral("bestTimeMs")).toDouble());
        r.bestScore = o.value(QStringLiteral("bestScore")).toInt();
        m_records.insert(it.key(), r);
    }
}

void Persistence::save() const {
    QJsonObject levels;
    for (auto it = m_records.constBegin(); it != m_records.constEnd(); ++it) {
        QJsonObject o;
        o.insert(QStringLiteral("completed"), it.value().completed);
        o.insert(QStringLiteral("bestMoves"), it.value().bestMoves);
        o.insert(QStringLiteral("bestTimeMs"), static_cast<double>(it.value().bestTimeMs));
        o.insert(QStringLiteral("bestScore"), it.value().bestScore);
        levels.insert(it.key(), o);
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("levels"), levels);

    QFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

bool Persistence::isCompleted(const QString &levelId) const {
    const auto it = m_records.find(levelId);
    return it != m_records.end() && it->completed;
}

Persistence::Record Persistence::record(const QString &levelId) const {
    return m_records.value(levelId);
}

bool Persistence::recordResult(const QString &levelId, int moves, long long timeMs, int score) {
    Record current = m_records.value(levelId);
    bool improved = false;

    if (!current.completed) {
        current = Record{true, moves, timeMs, score};
        improved = true;
    } else {
        if (moves < current.bestMoves) {
            current.bestMoves = moves;
            improved = true;
        }
        if (timeMs < current.bestTimeMs) {
            current.bestTimeMs = timeMs;
            improved = true;
        }
        if (score > current.bestScore) {
            current.bestScore = score;
            improved = true;
        }
    }

    current.completed = true;
    m_records.insert(levelId, current);
    save();
    return improved;
}

void Persistence::resetAll() {
    m_records.clear();
    save();
}
