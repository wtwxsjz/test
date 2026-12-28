#ifndef SCOREBOARD_H
#define SCOREBOARD_H

#include <QSet>
#include <QString>
#include "world_tour.h"

class ScoreBoard
{
public:
    ScoreBoard();

    void reset();
    void addPoint();

    // Preserved v1.3.0 interface (operates on active mode)
    void loadBest();
    bool commitBest();
    int current() const;
    int best() const;

    // World Tour v2.0.0 extensions
    void setMode(GameMode mode);
    GameMode mode() const;
    int bestForMode(GameMode mode) const;

    QString selectedSkinId() const;
    void setSelectedSkinId(const QString &skinId);

    bool isAchievementUnlocked(const QString &achievementId) const;
    bool unlockAchievement(const QString &achievementId);
    int unlockedAchievementCount() const;

private:
    GameMode currentMode;
    int currentScore;
    int bestRouteA;
    int bestRouteB;
    int bestEndless;
    QString skinId;
    QSet<QString> unlockedAchievements;
};

#endif // SCOREBOARD_H
