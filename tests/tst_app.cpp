#include <QtTest>

#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QStandardPaths>

#include "app/LevelManager.h"
#include "app/Persistence.h"

class TstApp : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void persistenceRoundTrip();
    void persistenceKeepsBest();
    void parseValidLevel();
    void rejectsUnbalancedLevel();
};

void TstApp::initTestCase() {
    // Redirect writable locations to a throwaway directory.
    QStandardPaths::setTestModeEnabled(true);
}

void TstApp::persistenceRoundTrip() {
    {
        Persistence p;
        QFile::remove(p.filePath());
        QVERIFY(p.recordResult("lvl", 5, 12000, 8000));
        QVERIFY(p.isCompleted("lvl"));
    }
    // Reload from disk in a fresh instance.
    Persistence p2;
    p2.load();
    QVERIFY(p2.isCompleted("lvl"));
    const auto rec = p2.record("lvl");
    QCOMPARE(rec.bestMoves, 5);
    QCOMPARE(rec.bestTimeMs, 12000LL);
    QCOMPARE(rec.bestScore, 8000);
}

void TstApp::persistenceKeepsBest() {
    Persistence p;
    QFile::remove(p.filePath());
    p.load();
    QVERIFY(p.recordResult("x", 10, 30000, 5000));
    // A worse run must not improve the record.
    QVERIFY(!p.recordResult("x", 12, 40000, 4000));
    // A faster run improves it.
    QVERIFY(p.recordResult("x", 8, 20000, 7000));
    const auto rec = p.record("x");
    QCOMPARE(rec.bestMoves, 8);
    QCOMPARE(rec.bestTimeMs, 20000LL);
    QCOMPARE(rec.bestScore, 7000);
}

void TstApp::parseValidLevel() {
    QJsonObject bus;
    bus.insert("id", 1);
    bus.insert("color", "red");
    bus.insert("capacity", 4);
    bus.insert("direction", "right");
    bus.insert("row", 0);
    bus.insert("col", 0);

    QJsonObject obj;
    obj.insert("id", "t1");
    obj.insert("name", "Test");
    obj.insert("rows", 1);
    obj.insert("cols", 4);
    obj.insert("platforms", 1);
    obj.insert("buses", QJsonArray{bus});
    obj.insert("queue", QJsonArray{"red", "red", "red", "red"});

    QString err;
    auto level = LevelManager::parseLevel(obj, &err);
    QVERIFY2(level.has_value(), err.toUtf8().constData());
    QCOMPARE(level->buses.size(), std::size_t(1));
    QCOMPARE(level->rows, 1);
    QCOMPARE(level->platforms, 1);
}

void TstApp::rejectsUnbalancedLevel() {
    QJsonObject bus;
    bus.insert("id", 1);
    bus.insert("color", "red");
    bus.insert("capacity", 4);
    bus.insert("direction", "right");
    bus.insert("row", 0);
    bus.insert("col", 0);

    QJsonObject obj;
    obj.insert("id", "t2");
    obj.insert("rows", 1);
    obj.insert("cols", 4);
    obj.insert("platforms", 1);
    obj.insert("buses", QJsonArray{bus});
    obj.insert("queue", QJsonArray{"red"}); // 1 passenger, 4 seats

    auto level = LevelManager::parseLevel(obj, nullptr);
    QVERIFY(!level.has_value());
}

QTEST_GUILESS_MAIN(TstApp)
#include "tst_app.moc"
