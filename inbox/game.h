#ifndef GAME_H
#define GAME_H

#include <QElapsedTimer>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QHash>
#include <QKeyEvent>
#include <QList>
#include <QMouseEvent>
#include <QPixmap>
#include <QPointF>
#include <QPushButton>
#include <QTimer>
#include <QVector>

#include "audio.h"
#include "bird.h"
#include "pipe.h"
#include "scoreboard.h"
#include "world_tour.h"

class Game : public QGraphicsView
{
    Q_OBJECT

public:
    explicit Game(QWidget *parent = nullptr);
    ~Game() override;

    bool isInitialized() const;

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void drawBackground(QPainter *painter, const QRectF &rect) override;
    void drawForeground(QPainter *painter, const QRectF &rect) override;

private slots:
    void gameLoop();
    void switchToRouteA();
    void switchToRouteB();
    void switchToEndless();
    void cycleSkin();
    void toggleAchievementsOverlay();
    void toggleMute();
    void togglePause();

private:
    enum class GameState {
        Ready,
        Running,
        Paused,
        GameOver,
        Victory
    };

    enum class TransitionStage {
        OldCountry,
        HighAltitudeSky,
        NewCountry
    };

    struct CloudTransition {
        bool active = false;
        qreal progress = 0.0;
        int fromIdx = 0;
        int toIdx = 0;
        QString skyKey;
        TransitionStage stage = TransitionStage::OldCountry;
        bool curtainVisible = false;
        qreal curtainY = -500.0;
        qreal skyPan = 0.0;
        qreal diveTiltDeg = 0.0;
        bool showBanner = true;
        bool bannerShown = false;
    };

    struct WeatherParticle {
        qreal x;
        qreal y;
        qreal vx;
        qreal vy;
        qreal size;
        qreal rot;
        qreal vrot;
        qreal sway;
        QColor color;
    };

    struct WindArc {
        qreal x;
        qreal y;
        qreal life;
        qreal maxLife;
        qreal radius;
    };

    struct SparkParticle {
        qreal x;
        qreal y;
        qreal vx;
        qreal vy;
        int life;
        int maxLife;
        QColor color;
    };

    struct BannerState {
        QString title;
        QString subtitle;
        int timer = 0;
    };

    struct FinishArch {
        bool active = false;
        qreal x = 0.0;
        bool crossed = false;
    };

    // Preserved v1.3.0 timing & shield constants
    static constexpr int kFrameMs = WorldTour::kFrameMs;
    static constexpr int kGameOverInputLockMs = 300;
    static constexpr int kFirstPowerUpPipe = 4;
    static constexpr int kPowerUpMinInterval = 16;
    static constexpr int kPowerUpMaxInterval = 24;
    static constexpr int kShieldDurationMs = 4000;
    static constexpr int kShieldImpactDurationMs = 360;
    static constexpr int kShieldFlashDurationMs = 70;
    static constexpr int kShieldShakeDurationMs = 120;
    static constexpr int kShieldSparkTicks = 16;
    static constexpr qreal kShieldRippleScale = 1.45;
    static constexpr qreal kShieldShakePixels = 4.0;
    static constexpr qreal kObstacleSpacing = 355.0;

    bool loadImages();
    QPixmap loadSingleImage(const QString &key, const QString &fileName);
    QPixmap buildStarPixmap() const;
    void setupHudToolbar();
    void updateToolbarState();
    void resetToReady(GameMode mode);
    void startRun();
    void finishRun(bool victory);

    int legLength() const;
    int destinationIndexForScore(int score) const;
    const Destination &currentDestination() const;

    void spawnObstacle(qreal startX);
    void clearObstacles();
    void startCountryTransition(int targetDestIdx, bool showBanner);
    void updateCountryTransition();
    void handleCollisions();
    void triggerShieldImpact(const QPointF &center);

    void initWeather();
    void spawnWeatherParticle(bool randomX);
    void updateWeatherAndVfx();
    void spawnVictoryConfetti();
    void unlockAchievementWithToast(const QString &achievementId);
    void checkRunAchievements(bool completedJourney);

    void drawCinemaBackground(QPainter *painter, const QPixmap &pix, qreal panT, qreal zoom, qreal liftY) const;
    void drawPhysicalCloudCurtain(QPainter *painter, qreal centerY) const;
    void drawFinishArch(QPainter *painter) const;
    void drawOverlayCards(QPainter *painter) const;

    QGraphicsScene *scene;
    QTimer *timer;
    Bird *bird;
    QList<Pipe *> pipes;
    QHash<QString, QPixmap> images;
    QPixmap starPixmap;

    AudioManager audio;
    ScoreBoard scoreBoard;

    bool initialized;
    GameState state;
    GameMode mode;
    bool showAchievementsPanel;

    int tickCount;
    int destFromIdx;
    int destToIdx;
    qreal bgPan;
    qreal bgPanFrom;
    qreal camZoom;
    qreal camLiftY;

    int obstacleCount;
    int legSpawned;
    int nextPowerUpPipe;
    int runFlaps;
    bool usedShieldHitInRun;
    bool pickedStarInRun;
    bool isNewRecordInRun;

    bool leftHeld;
    bool rightHeld;

    QElapsedTimer gameOverTimer;
    QElapsedTimer shieldTimer;
    QElapsedTimer shieldImpactTimer;
    bool shieldActive;
    bool shieldImpactActive;
    QPointF shieldImpactCenter;

    CloudTransition cloudTrans;
    FinishArch finishArch;
    BannerState countryBanner;
    BannerState achievementToast;

    QVector<WeatherParticle> weatherParticles;
    QVector<WindArc> windArcs;
    QVector<SparkParticle> shieldSparks;
    QVector<SparkParticle> confetti;

    // Floating Qt toolbar controls
    QPushButton *btnRouteA;
    QPushButton *btnRouteB;
    QPushButton *btnEndless;
    QPushButton *btnSkin;
    QPushButton *btnAchievements;
    QPushButton *btnMute;
};

#endif // GAME_H
