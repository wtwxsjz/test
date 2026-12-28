#include "scoreboard.h"

#include <QSettings>

namespace {
QSettings makeSettings()
{
    return QSettings(QStringLiteral("HUST-SE"), QStringLiteral("FlyBird"));
}
} // namespace

ScoreBoard::ScoreBoard()
    : currentMode(GameMode::RouteA)
    , currentScore(0)
    , bestRouteA(0)
    , bestRouteB(0)
    , bestEndless(0)
    , skinId(QStringLiteral("azure"))
{
    loadBest();
}

void ScoreBoard::reset()
{
    currentScore = 0;
}

void ScoreBoard::addPoint()
{
    ++currentScore;
}

void ScoreBoard::loadBest()
{
    QSettings settings = makeSettings();
    bestRouteA = settings.value(WorldTour::modeStorageKey(GameMode::RouteA), 0).toInt();
    bestRouteB = settings.value(WorldTour::modeStorageKey(GameMode::RouteB), 0).toInt();
    bestEndless = settings.value(WorldTour::modeStorageKey(GameMode::Endless),
                                 settings.value(QStringLiteral("best_score"), 0)).toInt();

    skinId = settings.value(QStringLiteral("worldtour_skin"), QStringLiteral("azure")).toString();
    if (WorldTour::skinIndexById(skinId) < 0) {
        skinId = QStringLiteral("azure");
    }

    unlockedAchievements.clear();
    const QStringList savedAch = settings.value(QStringLiteral("worldtour_achievements")).toStringList();
    for (const QString &id : savedAch) {
        if (!id.isEmpty()) {
            unlockedAchievements.insert(id);
        }
    }
}

bool ScoreBoard::commitBest()
{
    int *target = &bestRouteA;
    if (currentMode == GameMode::RouteB) {
        target = &bestRouteB;
    } else if (currentMode == GameMode::Endless) {
        target = &bestEndless;
    }

    if (currentScore <= *target) {
        return false;
    }

    *target = currentScore;
    QSettings settings = makeSettings();
    settings.setValue(WorldTour::modeStorageKey(currentMode), *target);
    if (currentMode == GameMode::Endless) {
        settings.setValue(QStringLiteral("best_score"), *target);
    }
    return true;
}

int ScoreBoard::current() const
{
    return currentScore;
}

int ScoreBoard::best() const
{
    return bestForMode(currentMode);
}

void ScoreBoard::setMode(GameMode mode)
{
    currentMode = mode;
}

GameMode ScoreBoard::mode() const
{
    return currentMode;
}

int ScoreBoard::bestForMode(GameMode mode) const
{
    switch (mode) {
    case GameMode::RouteA:  return bestRouteA;
    case GameMode::RouteB:  return bestRouteB;
    case GameMode::Endless: return bestEndless;
    }
    return bestRouteA;
}

QString ScoreBoard::selectedSkinId() const
{
    return skinId;
}

void ScoreBoard::setSelectedSkinId(const QString &newSkinId)
{
    skinId = newSkinId;
    QSettings settings = makeSettings();
    settings.setValue(QStringLiteral("worldtour_skin"), skinId);
}

bool ScoreBoard::isAchievementUnlocked(const QString &achievementId) const
{
    return unlockedAchievements.contains(achievementId);
}

bool ScoreBoard::unlockAchievement(const QString &achievementId)
{
    if (achievementId.isEmpty() || unlockedAchievements.contains(achievementId)) {
        return false;
    }
    unlockedAchievements.insert(achievementId);
    QSettings settings = makeSettings();
    settings.setValue(QStringLiteral("worldtour_achievements"),
                      QStringList(unlockedAchievements.begin(), unlockedAchievements.end()));
    return true;
}

int ScoreBoard::unlockedAchievementCount() const
{
    return static_cast<int>(unlockedAchievements.size());
}
