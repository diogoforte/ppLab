#pragma once

#include <QObject>
#include <QString>
#include <QHash>

// Local persistence of player progress using a JSON document stored under the
// platform's writable application data directory (works on desktop and mobile).
class Persistence : public QObject {
    Q_OBJECT
public:
    struct Record {
        bool completed = false;
        int bestMoves = 0;
        long long bestTimeMs = 0;
        int bestScore = 0;
    };

    explicit Persistence(QObject *parent = nullptr);

    void load();
    void save() const;

    bool isCompleted(const QString &levelId) const;
    Record record(const QString &levelId) const;

    // Stores a finished run, keeping the best (fewest moves, then fastest, then
    // highest score). Returns true when this run improved the stored record.
    bool recordResult(const QString &levelId, int moves, long long timeMs, int score);

    void resetAll();

    QString filePath() const { return m_filePath; }

private:
    QString m_filePath;
    QHash<QString, Record> m_records;
};
