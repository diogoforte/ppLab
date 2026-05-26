#pragma once

#include "core/Level.h"

#include <QFutureWatcher>
#include <QJsonObject>
#include <QObject>
#include <QVariantList>
#include <optional>
#include <vector>

class Persistence;

// Loads the bundled JSON levels (from the Qt resource system) on a worker
// thread via QtConcurrent, so the level-select screen never blocks while the
// files are parsed and validated.
class LevelManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList levels READ levels NOTIFY levelsChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
public:
    explicit LevelManager(Persistence *persistence, QObject *parent = nullptr);

    QVariantList levels() const;
    bool loading() const { return m_loading; }

    int count() const { return static_cast<int>(m_levels.size()); }
    std::optional<core::Level> levelAt(int index) const;

    Q_INVOKABLE void loadAsync();
    Q_INVOKABLE void resetProgress();

    // Re-emits levelsChanged so QML views refresh their derived data (e.g. best
    // scores) after a game finishes. Safe to call from other objects.
    void refresh();

    // Parses a single level object. Exposed for unit testing.
    static std::optional<core::Level> parseLevel(const QJsonObject &obj, QString *error = nullptr);

signals:
    void levelsChanged();
    void loadingChanged();
    void loadFailed(const QString &message);

private:
    void setLoading(bool loading);
    static std::vector<core::Level> loadFromResources(QStringList *errors);

    Persistence *m_persistence;
    std::vector<core::Level> m_levels;
    bool m_loading = false;
    QFutureWatcher<std::vector<core::Level>> m_watcher;
};
