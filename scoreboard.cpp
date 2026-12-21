#include "scoreboard.h"

#include <QSettings>
#include <QVariant>
#include <QtDebug>

ScoreBoard::ScoreBoard() : currentScore(0), bestScore(0) {
    loadBest();
}

void ScoreBoard::reset() {
    currentScore = 0;
}

int ScoreBoard::addPoint() {
    return ++currentScore;
}

void ScoreBoard::loadBest() {
    QSettings settings(QStringLiteral("HUST-SE"),
                       QStringLiteral("FlyBird"));
    bool ok = false;
    const int value =
        settings.value(QStringLiteral("bestScore"), 0).toInt(&ok);
    bestScore = (ok && value >= 0) ? value : 0;
}

bool ScoreBoard::commitBest() {
    if (currentScore <= bestScore) {
        return false;
    }

    bestScore = currentScore;

    QSettings settings(QStringLiteral("HUST-SE"),
                       QStringLiteral("FlyBird"));
    settings.setValue(QStringLiteral("bestScore"), bestScore);
    settings.sync();

    if (settings.status() != QSettings::NoError) {
        qWarning() << "bestScore persist failed:" << settings.status();
    }

    return true;
}

int ScoreBoard::current() const {
    return currentScore;
}

int ScoreBoard::best() const {
    return bestScore;
}
