#include "world_tour.h"

namespace WorldTour {

const QVector<Destination> &destinations()
{
    static const QVector<Destination> kList = {
        // Year 1 (Route A - Classic)
        {
            QStringLiteral("jp"), 0, Season::Spring,
            QStringLiteral("🌸"), QStringLiteral("🌸日本"),
            QStringLiteral("春 · 日本"), QStringLiteral("东京塔与富士山 · 樱吹雪"),
            QStringLiteral("bg_jp"), QStringLiteral("tree_spring"), QStringLiteral("sky_spring"),
            ParticleKind::Sakura,
            QColor(252, 246, 242, 38), QColor(255, 248, 224, 56), QColor(0, 0, 0, 0)
        },
        {
            QStringLiteral("eg"), 0, Season::Summer,
            QStringLiteral("☀️"), QStringLiteral("☀️埃及"),
            QStringLiteral("夏 · 埃及"), QStringLiteral("吉萨金字塔 · 尼罗河绿洲"),
            QStringLiteral("bg_eg"), QStringLiteral("tree_summer"), QStringLiteral("sky_summer"),
            ParticleKind::Mote,
            QColor(255, 244, 218, 30), QColor(255, 236, 174, 64), QColor(255, 236, 190, 36)
        },
        {
            QStringLiteral("fr"), 0, Season::Autumn,
            QStringLiteral("🍁"), QStringLiteral("🍁巴黎"),
            QStringLiteral("秋 · 法国巴黎"), QStringLiteral("埃菲尔铁塔 · 塞纳河梧桐"),
            QStringLiteral("bg_fr"), QStringLiteral("tree_autumn"), QStringLiteral("sky_autumn"),
            ParticleKind::Leaf,
            QColor(252, 236, 218, 36), QColor(255, 214, 158, 56), QColor(255, 204, 160, 46)
        },
        {
            QStringLiteral("ch"), 0, Season::Winter,
            QStringLiteral("❄️"), QStringLiteral("❄️瑞士"),
            QStringLiteral("冬 · 瑞士"), QStringLiteral("阿尔卑斯雪峰 · 暖灯木屋"),
            QStringLiteral("bg_ch"), QStringLiteral("tree_winter"), QStringLiteral("sky_winter"),
            ParticleKind::Snow,
            QColor(220, 238, 255, 28), QColor(170, 238, 224, 32), QColor(182, 214, 248, 56)
        },
        // Year 2 (Route B - Hidden Gems)
        {
            QStringLiteral("nl"), 1, Season::Spring,
            QStringLiteral("🌷"), QStringLiteral("🌷荷兰"),
            QStringLiteral("春 · 荷兰"), QStringLiteral("风车田与郁金香花海"),
            QStringLiteral("bg_nl"), QStringLiteral("tree_spring"), QStringLiteral("sky_spring"),
            ParticleKind::Tulip,
            QColor(250, 248, 238, 36), QColor(255, 250, 220, 52), QColor(0, 0, 0, 0)
        },
        {
            QStringLiteral("gr"), 1, Season::Summer,
            QStringLiteral("🌊"), QStringLiteral("🌊希腊"),
            QStringLiteral("夏 · 希腊圣托里尼"), QStringLiteral("爱琴海蓝顶白屋"),
            QStringLiteral("bg_gr"), QStringLiteral("tree_summer"), QStringLiteral("sky_summer"),
            ParticleKind::Glint,
            QColor(242, 250, 255, 30), QColor(255, 252, 236, 56), QColor(0, 0, 0, 0)
        },
        {
            QStringLiteral("cn"), 1, Season::Autumn,
            QStringLiteral("🏮"), QStringLiteral("🏮中国"),
            QStringLiteral("秋 · 中国长城"), QStringLiteral("层林尽染 · 漫山红叶"),
            QStringLiteral("bg_cn"), QStringLiteral("tree_autumn"), QStringLiteral("sky_autumn"),
            ParticleKind::Maple,
            QColor(252, 236, 214, 34), QColor(255, 214, 162, 52), QColor(255, 198, 152, 46)
        },
        {
            QStringLiteral("is"), 1, Season::Winter,
            QStringLiteral("🌌"), QStringLiteral("🌌冰岛"),
            QStringLiteral("冬 · 冰岛"), QStringLiteral("极光海湾 · 冰川渔村"),
            QStringLiteral("bg_is"), QStringLiteral("tree_winter"), QStringLiteral("sky_winter"),
            ParticleKind::Snow,
            QColor(210, 236, 252, 26), QColor(134, 239, 172, 36), QColor(168, 206, 246, 64)
        }
    };
    return kList;
}

const QVector<BirdSkin> &skins()
{
    static const QVector<BirdSkin> kSkins = {
        {
            QStringLiteral("azure"), QStringLiteral("晴空蓝雀"), QColor(QStringLiteral("#bae6fd")),
            QStringLiteral("bird_azure_up"), QStringLiteral("bird_azure_mid"), QStringLiteral("bird_azure_down")
        },
        {
            QStringLiteral("sakura"), QStringLiteral("樱花红雀"), QColor(QStringLiteral("#fbcfe8")),
            QStringLiteral("bird_sakura_up"), QStringLiteral("bird_sakura_mid"), QStringLiteral("bird_sakura_down")
        },
        {
            QStringLiteral("amber"), QStringLiteral("琥珀金雀"), QColor(QStringLiteral("#fde68a")),
            QStringLiteral("bird_amber_up"), QStringLiteral("bird_amber_mid"), QStringLiteral("bird_amber_down")
        },
        {
            QStringLiteral("snow"), QStringLiteral("雪国银雀"), QColor(QStringLiteral("#f1f5f9")),
            QStringLiteral("bird_snow_up"), QStringLiteral("bird_snow_mid"), QStringLiteral("bird_snow_down")
        }
    };
    return kSkins;
}

const QVector<AchievementDef> &achievements()
{
    static const QVector<AchievementDef> kAch = {
        { QStringLiteral("j_routeA"), true,  QStringLiteral("🌍"), QStringLiteral("经典航线通关"), QStringLiteral("完成经典航线（日/埃/法/瑞）40 分终点") },
        { QStringLiteral("j_routeB"), true,  QStringLiteral("🧭"), QStringLiteral("秘境航线通关"), QStringLiteral("完成秘境航线（荷/希/中/冰）40 分终点") },
        { QStringLiteral("j_nohit"),  true,  QStringLiteral("✨"), QStringLiteral("无伤环游"),     QStringLiteral("闯关模式全程零护盾抵伤且通关") },
        { QStringLiteral("j_nostar"), true,  QStringLiteral("🕊️"), QStringLiteral("轻装上阵"),     QStringLiteral("闯关模式不拾取季风护佑完成通关") },
        { QStringLiteral("e_year1"),  false, QStringLiteral("🗺️"), QStringLiteral("初历四季"),     QStringLiteral("无尽模式单局飞完第一轮四季（24分）") },
        { QStringLiteral("e_all8"),   false, QStringLiteral("🌐"), QStringLiteral("环游八境"),     QStringLiteral("无尽模式单局打卡全部两轮 8 处地标（56分）") },
        { QStringLiteral("e_40"),     false, QStringLiteral("🌬️"), QStringLiteral("顺风破浪"),     QStringLiteral("无尽模式单局突破 40 分") },
        { QStringLiteral("e_flaps"),  false, QStringLiteral("🪶"), QStringLiteral("百羽展翼"),     QStringLiteral("单局优雅振翅满 100 次") }
    };
    return kAch;
}

int skinIndexById(const QString &skinId)
{
    const auto &list = skins();
    for (int i = 0; i < list.size(); ++i) {
        if (list[i].id == skinId) {
            return i;
        }
    }
    return 0;
}

QString skyKeyForSeason(Season season)
{
    switch (season) {
    case Season::Spring: return QStringLiteral("sky_spring");
    case Season::Summer: return QStringLiteral("sky_summer");
    case Season::Autumn: return QStringLiteral("sky_autumn");
    case Season::Winter: return QStringLiteral("sky_winter");
    }
    return QStringLiteral("sky_spring");
}

QString modeDisplayName(GameMode mode)
{
    switch (mode) {
    case GameMode::RouteA:  return QStringLiteral("经典航线 A");
    case GameMode::RouteB:  return QStringLiteral("秘境航线 B");
    case GameMode::Endless: return QStringLiteral("无尽环游");
    }
    return QStringLiteral("经典航线 A");
}

QString modeStorageKey(GameMode mode)
{
    switch (mode) {
    case GameMode::RouteA:  return QStringLiteral("best_route_a");
    case GameMode::RouteB:  return QStringLiteral("best_route_b");
    case GameMode::Endless: return QStringLiteral("best_endless");
    }
    return QStringLiteral("best_route_a");
}

} // namespace WorldTour
