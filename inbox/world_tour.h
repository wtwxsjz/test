#ifndef WORLD_TOUR_H
#define WORLD_TOUR_H

#include <QColor>
#include <QString>
#include <QVector>

enum class GameMode {
    RouteA,   // Year 1: Japan -> Egypt -> France -> Switzerland (40 pts)
    RouteB,   // Year 2: Netherlands -> Greece -> China -> Iceland (40 pts)
    Endless   // Continuous 8-destination loop (8 pts per country)
};

enum class Season {
    Spring,
    Summer,
    Autumn,
    Winter
};

enum class ParticleKind {
    Sakura,
    Mote,
    Leaf,
    Snow,
    Tulip,
    Glint,
    Maple
};

struct Destination {
    QString id;
    int cycle; // 0 = Route A, 1 = Route B
    Season season;
    QString icon;
    QString shortLabel;
    QString title;
    QString subtitle;
    QString bgKey;
    QString treeKey;
    QString skyKey;
    ParticleKind particle;
    QColor hazeColor;
    QColor beamColor;
    QColor cloudTint;
};

struct BirdSkin {
    QString id;
    QString name;
    QColor featherColor;
    QString upKey;
    QString midKey;
    QString downKey;
};

struct AchievementDef {
    QString id;
    bool isJourney; // true = Journey mode, false = Endless mode
    QString icon;
    QString name;
    QString description;
};

namespace WorldTour {

constexpr int kSceneWidth = 960;
constexpr int kSceneHeight = 540;
constexpr int kFrameMs = 20;
constexpr int kJourneyGoal = 40;
constexpr int kJourneyLegLen = 10;
constexpr int kEndlessLegLen = 8;

const QVector<Destination> &destinations();
const QVector<BirdSkin> &skins();
const QVector<AchievementDef> &achievements();

int skinIndexById(const QString &skinId);
QString skyKeyForSeason(Season season);
QString modeDisplayName(GameMode mode);
QString modeStorageKey(GameMode mode);

} // namespace WorldTour

#endif // WORLD_TOUR_H
