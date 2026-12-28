#include "game.h"
#include "difficulty.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QPair>
#include <QPainterPath>
#include <QPen>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>

namespace {

qreal smoothStep(qreal t)
{
    const qreal c = std::clamp<qreal>(t, 0.0, 1.0);
    return c * c * (3.0 - 2.0 * c);
}

} // namespace

Game::Game(QWidget *parent)
    : QGraphicsView(parent)
    , scene(nullptr)
    , timer(nullptr)
    , bird(nullptr)
    , initialized(false)
    , state(GameState::Ready)
    , mode(GameMode::RouteA)
    , showAchievementsPanel(false)
    , tickCount(0)
    , destFromIdx(0)
    , destToIdx(0)
    , bgPan(0.0)
    , bgPanFrom(0.0)
    , camZoom(1.34)
    , camLiftY(0.0)
    , obstacleCount(0)
    , legSpawned(0)
    , nextPowerUpPipe(kFirstPowerUpPipe)
    , runFlaps(0)
    , usedShieldHitInRun(false)
    , pickedStarInRun(false)
    , isNewRecordInRun(false)
    , leftHeld(false)
    , rightHeld(false)
    , shieldActive(false)
    , shieldImpactActive(false)
    , btnRouteA(nullptr)
    , btnRouteB(nullptr)
    , btnEndless(nullptr)
    , btnSkin(nullptr)
    , btnAchievements(nullptr)
    , btnMute(nullptr)
{
    setWindowTitle(QStringLiteral("FlyBird v2.0 — 吉卜力四季环球旅行"));
    setFixedSize(WorldTour::kSceneWidth, WorldTour::kSceneHeight);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFrameShape(QFrame::NoFrame);
    setRenderHint(QPainter::Antialiasing, true);
    setRenderHint(QPainter::SmoothPixmapTransform, true);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setFocusPolicy(Qt::StrongFocus);

    scene = new QGraphicsScene(0, 0, WorldTour::kSceneWidth, WorldTour::kSceneHeight, this);
    setScene(scene);

    loadImages();
    starPixmap = buildStarPixmap();

    const auto &skinList = WorldTour::skins();
    const int skinIdx = WorldTour::skinIndexById(scoreBoard.selectedSkinId());
    const BirdSkin &skin = skinList[skinIdx];
    bird = new Bird(images.value(skin.upKey), images.value(skin.midKey), images.value(skin.downKey));
    scene->addItem(bird);

    setupHudToolbar();
    resetToReady(GameMode::RouteA);

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Game::gameLoop);
    timer->start(kFrameMs);

    initialized = true;
}

Game::~Game()
{
    clearObstacles();
}

bool Game::isInitialized() const
{
    return initialized;
}

bool Game::loadImages()
{
    const QList<QPair<QString, QString>> manifest = {
        { QStringLiteral("bg_jp"), QStringLiteral("bg_jp.jpg") },
        { QStringLiteral("bg_eg"), QStringLiteral("bg_eg.jpg") },
        { QStringLiteral("bg_fr"), QStringLiteral("bg_fr.jpg") },
        { QStringLiteral("bg_ch"), QStringLiteral("bg_ch.jpg") },
        { QStringLiteral("bg_nl"), QStringLiteral("bg_nl.jpg") },
        { QStringLiteral("bg_gr"), QStringLiteral("bg_gr.jpg") },
        { QStringLiteral("bg_cn"), QStringLiteral("bg_cn.jpg") },
        { QStringLiteral("bg_is"), QStringLiteral("bg_is.jpg") },

        { QStringLiteral("sky_spring"), QStringLiteral("sky_spring.jpg") },
        { QStringLiteral("sky_summer"), QStringLiteral("sky_summer.jpg") },
        { QStringLiteral("sky_autumn"), QStringLiteral("sky_autumn.jpg") },
        { QStringLiteral("sky_winter"), QStringLiteral("sky_winter.jpg") },

        { QStringLiteral("tree_spring"), QStringLiteral("tree_spring.png") },
        { QStringLiteral("tree_summer"), QStringLiteral("tree_summer.png") },
        { QStringLiteral("tree_autumn"), QStringLiteral("tree_autumn.png") },
        { QStringLiteral("tree_winter"), QStringLiteral("tree_winter.png") },
        { QStringLiteral("cloud_lg"), QStringLiteral("cloud_lg.png") },
        { QStringLiteral("cloud_md"), QStringLiteral("cloud_md.png") },

        { QStringLiteral("bird_azure_up"),   QStringLiteral("bird_azure_up.png") },
        { QStringLiteral("bird_azure_mid"),  QStringLiteral("bird_azure_mid.png") },
        { QStringLiteral("bird_azure_down"), QStringLiteral("bird_azure_down.png") },
        { QStringLiteral("bird_sakura_up"),   QStringLiteral("bird_sakura_up.png") },
        { QStringLiteral("bird_sakura_mid"),  QStringLiteral("bird_sakura_mid.png") },
        { QStringLiteral("bird_sakura_down"), QStringLiteral("bird_sakura_down.png") },
        { QStringLiteral("bird_amber_up"),   QStringLiteral("bird_amber_up.png") },
        { QStringLiteral("bird_amber_mid"),  QStringLiteral("bird_amber_mid.png") },
        { QStringLiteral("bird_amber_down"), QStringLiteral("bird_amber_down.png") },
        { QStringLiteral("bird_snow_up"),   QStringLiteral("bird_snow_up.png") },
        { QStringLiteral("bird_snow_mid"),  QStringLiteral("bird_snow_mid.png") },
        { QStringLiteral("bird_snow_down"), QStringLiteral("bird_snow_down.png") }
    };

    for (const auto &entry : manifest) {
        images.insert(entry.first, loadSingleImage(entry.first, entry.second));
    }
    return true;
}

QPixmap Game::loadSingleImage(const QString &key, const QString &fileName)
{
    QPixmap pix(QStringLiteral(":/assets/images/") + fileName);
    if (!pix.isNull()) {
        return pix;
    }

    const QStringList candidates = {
        QDir::currentPath() + QStringLiteral("/assets/images/") + fileName,
        QCoreApplication::applicationDirPath() + QStringLiteral("/assets/images/") + fileName
    };
    for (const QString &path : candidates) {
        if (QFile::exists(path)) {
            QPixmap localPix(path);
            if (!localPix.isNull()) {
                return localPix;
            }
        }
    }

    // Graceful watercolor fallback placeholder so the app never crashes if assets are missing
    if (key.startsWith(QStringLiteral("bg_")) || key.startsWith(QStringLiteral("sky_"))) {
        QPixmap fallback(WorldTour::kSceneWidth, WorldTour::kSceneHeight);
        QPainter p(&fallback);
        QLinearGradient grad(0, 0, 0, WorldTour::kSceneHeight);
        grad.setColorAt(0.0, QColor(145, 198, 232));
        grad.setColorAt(0.65, QColor(246, 236, 214));
        grad.setColorAt(1.0, QColor(168, 206, 158));
        p.fillRect(fallback.rect(), grad);
        return fallback;
    }

    QPixmap sprite(180, 180);
    sprite.fill(Qt::transparent);
    QPainter p(&sprite);
    p.setRenderHint(QPainter::Antialiasing, true);
    if (key.startsWith(QStringLiteral("cloud_"))) {
        p.setBrush(QColor(255, 253, 248, 235));
        p.setPen(Qt::NoPen);
        p.drawEllipse(20, 65, 140, 72);
        p.drawEllipse(52, 42, 86, 70);
    } else if (key.startsWith(QStringLiteral("tree_"))) {
        p.setBrush(QColor(118, 86, 62));
        p.setPen(Qt::NoPen);
        p.drawRect(78, 95, 24, 85);
        p.setBrush(QColor(112, 168, 120));
        p.drawEllipse(28, 16, 124, 108);
    } else {
        p.setBrush(QColor(96, 178, 230));
        p.setPen(QPen(QColor(42, 74, 108), 3));
        p.drawEllipse(36, 48, 108, 84);
    }
    return sprite;
}

QPixmap Game::buildStarPixmap() const
{
    QPixmap pix(44, 44);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);

    QRadialGradient glow(22, 22, 20);
    glow.setColorAt(0.0, QColor(255, 245, 180, 220));
    glow.setColorAt(0.6, QColor(253, 224, 71, 110));
    glow.setColorAt(1.0, QColor(253, 224, 71, 0));
    p.setBrush(glow);
    p.setPen(Qt::NoPen);
    p.drawEllipse(2, 2, 40, 40);

    QPainterPath star;
    const QPointF c(22.0, 22.0);
    for (int i = 0; i < 10; ++i) {
        const qreal r = (i % 2 == 0) ? 14.0 : 6.2;
        const qreal angle = -1.5707963 + i * 0.6283185;
        const QPointF pt(c.x() + std::cos(angle) * r, c.y() + std::sin(angle) * r);
        if (i == 0) {
            star.moveTo(pt);
        } else {
            star.lineTo(pt);
        }
    }
    star.closeSubpath();

    p.setBrush(QColor(255, 241, 146));
    p.setPen(QPen(QColor(217, 119, 6), 2.0));
    p.drawPath(star);
    return pix;
}

void Game::setupHudToolbar()
{
    const QString btnStyle = QStringLiteral(
        "QPushButton {"
        "  background-color: rgba(255, 251, 242, 215);"
        "  color: #3a3228;"
        "  border: 1px solid rgba(154, 134, 104, 150);"
        "  border-radius: 12px;"
        "  padding: 4px 10px;"
        "  font-size: 12px;"
        "  font-weight: 600;"
        "}"
        "QPushButton:hover { background-color: rgba(255, 253, 248, 245); }"
        "QPushButton:checked {"
        "  background-color: #4f7766;"
        "  color: #fffdf8;"
        "  border-color: #3d6152;"
        "}"
    );

    auto makeBtn = [&](const QString &text, int x, int w, bool checkable) {
        auto *b = new QPushButton(text, this);
        b->setGeometry(x, 12, w, 28);
        b->setStyleSheet(btnStyle);
        b->setCheckable(checkable);
        b->setFocusPolicy(Qt::NoFocus);
        return b;
    };

    btnRouteA = makeBtn(QStringLiteral("经典A"), 14, 68, true);
    btnRouteB = makeBtn(QStringLiteral("秘境B"), 86, 68, true);
    btnEndless = makeBtn(QStringLiteral("无尽"), 158, 56, true);

    btnSkin = makeBtn(QStringLiteral("换羽"), 712, 76, false);
    btnAchievements = makeBtn(QStringLiteral("成就"), 794, 76, true);
    btnMute = makeBtn(QStringLiteral("音效开"), 876, 70, true);

    connect(btnRouteA, &QPushButton::clicked, this, &Game::switchToRouteA);
    connect(btnRouteB, &QPushButton::clicked, this, &Game::switchToRouteB);
    connect(btnEndless, &QPushButton::clicked, this, &Game::switchToEndless);
    connect(btnSkin, &QPushButton::clicked, this, &Game::cycleSkin);
    connect(btnAchievements, &QPushButton::clicked, this, &Game::toggleAchievementsOverlay);
    connect(btnMute, &QPushButton::clicked, this, &Game::toggleMute);
}

void Game::updateToolbarState()
{
    if (!btnRouteA) {
        return;
    }
    btnRouteA->setChecked(mode == GameMode::RouteA);
    btnRouteB->setChecked(mode == GameMode::RouteB);
    btnEndless->setChecked(mode == GameMode::Endless);
    btnAchievements->setChecked(showAchievementsPanel);
    btnMute->setChecked(audio.isMuted());
    btnMute->setText(audio.isMuted() ? QStringLiteral("静音") : QStringLiteral("音效开"));

    const int skinIdx = WorldTour::skinIndexById(scoreBoard.selectedSkinId());
    btnSkin->setText(WorldTour::skins()[skinIdx].name.left(4));
}

void Game::resetToReady(GameMode newMode)
{
    mode = newMode;
    scoreBoard.setMode(mode);
    scoreBoard.reset();

    state = GameState::Ready;
    showAchievementsPanel = false;
    clearObstacles();

    destFromIdx = (mode == GameMode::RouteB) ? 4 : 0;
    destToIdx = destFromIdx;
    bgPan = 0.0;
    bgPanFrom = 0.0;
    camZoom = 1.34;
    camLiftY = 0.0;

    obstacleCount = 0;
    legSpawned = 0;
    nextPowerUpPipe = kFirstPowerUpPipe;
    runFlaps = 0;
    usedShieldHitInRun = false;
    pickedStarInRun = false;
    isNewRecordInRun = false;

    leftHeld = false;
    rightHeld = false;
    shieldActive = false;
    shieldImpactActive = false;

    cloudTrans = CloudTransition{};
    finishArch = FinishArch{};
    countryBanner = BannerState{};
    windArcs.clear();
    shieldSparks.clear();
    confetti.clear();

    bird->reset();
    initWeather();
    updateToolbarState();
    viewport()->update();
}

void Game::startRun()
{
    showAchievementsPanel = false;
    state = GameState::Running;
    scoreBoard.reset();
    clearObstacles();

    destFromIdx = (mode == GameMode::RouteB) ? 4 : 0;
    destToIdx = destFromIdx;
    bgPan = 0.0;
    bgPanFrom = 0.0;
    camZoom = 1.34;
    camLiftY = 0.0;

    obstacleCount = 0;
    legSpawned = 0;
    nextPowerUpPipe = kFirstPowerUpPipe;
    runFlaps = 0;
    usedShieldHitInRun = false;
    pickedStarInRun = false;
    isNewRecordInRun = false;
    shieldActive = false;
    shieldImpactActive = false;
    cloudTrans = CloudTransition{};
    finishArch = FinishArch{};
    confetti.clear();

    bird->reset();
    bird->flap();
    ++runFlaps;
    audio.playFlap();
    windArcs.push_back({ bird->x() + 10.0, bird->y() + 44.0, 14.0, 14.0, 16.0 });

    const Destination &startDest = currentDestination();
    countryBanner = { startDest.icon + QStringLiteral(" ") + startDest.title, startDest.subtitle, 130 };

    spawnObstacle(WorldTour::kSceneWidth + 130.0);
    updateToolbarState();
}

void Game::finishRun(bool victory)
{
    state = victory ? GameState::Victory : GameState::GameOver;
    leftHeld = false;
    rightHeld = false;
    bird->setHorizontalInput(0);
    gameOverTimer.restart();

    isNewRecordInRun = scoreBoard.commitBest();
    if (victory) {
        spawnVictoryConfetti();
        audio.playNewRecord();
    } else if (isNewRecordInRun) {
        audio.playNewRecord();
    } else {
        audio.playHit();
    }

    checkRunAchievements(victory);
    viewport()->update();
}

int Game::legLength() const
{
    return (mode == GameMode::Endless) ? WorldTour::kEndlessLegLen : WorldTour::kJourneyLegLen;
}

int Game::destinationIndexForScore(int score) const
{
    const int leg = legLength();
    if (mode == GameMode::RouteA) {
        return std::min(3, score / leg);
    }
    if (mode == GameMode::RouteB) {
        return 4 + std::min(3, score / leg);
    }
    return (score / leg) % WorldTour::destinations().size();
}

const Destination &Game::currentDestination() const
{
    return WorldTour::destinations()[std::clamp(destToIdx, 0, static_cast<int>(WorldTour::destinations().size()) - 1)];
}

void Game::spawnObstacle(qreal startX)
{
    // Pre-season cutoff: never spawn during cloud transition or after current country's final tree
    if (cloudTrans.active) {
        return;
    }
    if (legSpawned >= legLength()) {
        return;
    }
    if ((mode == GameMode::RouteA || mode == GameMode::RouteB) && obstacleCount >= WorldTour::kJourneyGoal) {
        if (!finishArch.active) {
            finishArch = { true, WorldTour::kSceneWidth + 120.0, false };
        }
        return;
    }

    ++obstacleCount;
    ++legSpawned;

    const auto profile = DifficultyController::profileForScore(scoreBoard.current());
    const int gapH = profile.gap;
    const int maxTop = std::max(130, WorldTour::kSceneHeight - gapH - 132);
    const int gapTop = QRandomGenerator::global()->bounded(118, maxTop);

    bool withStar = false;
    if (obstacleCount >= nextPowerUpPipe) {
        withStar = true;
        nextPowerUpPipe = obstacleCount + QRandomGenerator::global()->bounded(kPowerUpMinInterval, kPowerUpMaxInterval + 1);
    }

    const Destination &dest = currentDestination();
    Pipe *pipe = new Pipe(startX,
                          gapTop,
                          gapH,
                          WorldTour::kSceneHeight,
                          images.value(dest.treeKey),
                          images.value(QStringLiteral("cloud_lg")),
                          images.value(QStringLiteral("cloud_md")),
                          withStar,
                          starPixmap);
    scene->addItem(pipe);
    pipes.append(pipe);
}

void Game::clearObstacles()
{
    for (Pipe *pipe : pipes) {
        scene->removeItem(pipe);
        delete pipe;
    }
    pipes.clear();
}

void Game::startCountryTransition(int targetDestIdx, bool showBanner)
{
    if (cloudTrans.active || targetDestIdx == destToIdx) {
        return;
    }
    const auto &dests = WorldTour::destinations();
    const int clampedTarget = std::clamp(targetDestIdx, 0, static_cast<int>(dests.size()) - 1);

    cloudTrans.active = true;
    cloudTrans.progress = 0.0;
    cloudTrans.fromIdx = destToIdx;
    cloudTrans.toIdx = clampedTarget;
    cloudTrans.skyKey = WorldTour::skyKeyForSeason(dests[clampedTarget].season);
    cloudTrans.stage = TransitionStage::OldCountry;
    cloudTrans.curtainVisible = true;
    cloudTrans.curtainY = -WorldTour::kSceneHeight * 0.85;
    cloudTrans.skyPan = 0.0;
    cloudTrans.diveTiltDeg = 0.0;
    cloudTrans.showBanner = showBanner;
    cloudTrans.bannerShown = false;
    bgPanFrom = bgPan;
}

void Game::updateCountryTransition()
{
    // 195 ticks @ 20ms (~3.9 seconds total): ~0.85s climb + ~2.0s cloud-sea glide + ~1.0s dive
    cloudTrans.progress += 1.0 / 195.0;
    const qreal p = std::clamp<qreal>(cloudTrans.progress, 0.0, 1.0);
    const qreal H = WorldTour::kSceneHeight;

    if (p < 0.22) {
        // PHASE 1: Ascend through cloud deck -> opaque physical cloud curtain sweeps DOWN
        const qreal u = smoothStep(p / 0.22);
        cloudTrans.curtainVisible = true;
        cloudTrans.curtainY = (-H * 0.85) + u * (H * 2.75);
        camLiftY = u * 90.0;
        camZoom = 1.34 - u * 0.08;
        cloudTrans.diveTiltDeg = -14.0 * std::sin(u * 3.14159265);

        if (cloudTrans.stage == TransitionStage::OldCountry && u >= 0.48) {
            cloudTrans.stage = TransitionStage::HighAltitudeSky;
            camLiftY = 0.0;
            camZoom = 1.26;
            clearObstacles();
            legSpawned = 0;
        }
        bird->setAutopilotPose(178.0, cloudTrans.diveTiltDeg, (tickCount % 14) == 0);
    } else if (p < 0.74) {
        // PHASE 2: Relaxing ~2.0s high-altitude cloud-sea sky breather (unique seasonal sky!)
        const qreal u = (p - 0.22) / 0.52;
        cloudTrans.curtainVisible = false;
        cloudTrans.skyPan = u;
        camLiftY = 0.0;
        camZoom = 1.26;
        cloudTrans.diveTiltDeg = std::sin(tickCount * 0.06) * 3.5;

        const qreal targetY = 178.0 + std::sin(tickCount * 0.075) * 14.0;
        bird->setAutopilotPose(targetY, cloudTrans.diveTiltDeg, (tickCount % 32) == 0);
    } else {
        // PHASE 3: Swooping dive down beneath the clouds -> curtain sweeps UP overhead
        const qreal u = smoothStep((p - 0.74) / 0.26);
        cloudTrans.curtainVisible = true;
        cloudTrans.curtainY = (H * 1.90) - u * (H * 2.75);
        cloudTrans.diveTiltDeg = std::sin(u * 3.14159265) * 22.0;

        if (cloudTrans.stage == TransitionStage::HighAltitudeSky && u >= 0.48) {
            cloudTrans.stage = TransitionStage::NewCountry;
            destFromIdx = cloudTrans.fromIdx;
            destToIdx = cloudTrans.toIdx;
            bgPan = 0.0;
            camZoom = 1.34;
            camLiftY = 0.0;
            initWeather();

            if (!cloudTrans.bannerShown && cloudTrans.showBanner) {
                cloudTrans.bannerShown = true;
                const Destination &d = currentDestination();
                countryBanner = { d.icon + QStringLiteral(" ") + d.title, d.subtitle, 140 };
            }
        }

        if (cloudTrans.stage == TransitionStage::NewCountry) {
            const qreal v = std::min<qreal>(1.0, (u - 0.48) / 0.52);
            camLiftY = (1.0 - v) * 48.0;
            camZoom = 1.30 + v * 0.04;
        }

        const qreal targetY = 178.0 + u * 86.0 + std::sin(u * 3.14159265) * 22.0;
        bird->setAutopilotPose(targetY, cloudTrans.diveTiltDeg, false);
    }

    if (p >= 1.0) {
        cloudTrans.active = false;
        cloudTrans.curtainVisible = false;
        cloudTrans.progress = 0.0;
        camLiftY = 0.0;
        camZoom = 1.34;
        cloudTrans.diveTiltDeg = 0.0;
        bird->releaseAutopilot(-2.2);
        spawnObstacle(WorldTour::kSceneWidth + 190.0);
    }
}

void Game::handleCollisions()
{
    if (cloudTrans.active) {
        return;
    }

    if (bird->isOutOfBounds(WorldTour::kSceneHeight)) {
        if (shieldActive) {
            usedShieldHitInRun = true;
            triggerShieldImpact(QPointF(bird->x() + 36.0, WorldTour::kSceneHeight - 36.0));
            bird->flap();
        } else {
            finishRun(false);
            return;
        }
    }

    for (Pipe *pipe : pipes) {
        // Check Invincibility Star pickup first
        if (pipe->hasPowerUp() && bird->collidesWithItem(pipe->powerUpItem())) {
            pipe->consumePowerUp();
            pickedStarInRun = true;
            shieldActive = true;
            shieldTimer.restart();
            audio.playScore();
            triggerShieldImpact(bird->pos() + QPointF(36.0, 36.0));
        }

        // Check Cloud / Tree collision
        if (!pipe->shieldCollisionAbsorbed && bird->collidesWithItem(pipe)) {
            if (shieldActive) {
                pipe->shieldCollisionAbsorbed = true;
                usedShieldHitInRun = true;
                audio.playScore();
                triggerShieldImpact(bird->pos() + QPointF(36.0, 36.0));
            } else {
                finishRun(false);
                return;
            }
        }
    }
}

void Game::triggerShieldImpact(const QPointF &center)
{
    shieldImpactActive = true;
    shieldImpactCenter = center;
    shieldImpactTimer.restart();

    for (int i = 0; i < 16; ++i) {
        const qreal angle = (6.283185 * i) / 16.0;
        const qreal spd = 2.6 + QRandomGenerator::global()->generateDouble() * 3.8;
        shieldSparks.push_back({
            center.x(),
            center.y(),
            std::cos(angle) * spd,
            std::sin(angle) * spd,
            kShieldSparkTicks,
            kShieldSparkTicks,
            (i % 2 == 0) ? QColor(254, 240, 138) : QColor(186, 230, 253)
        });
    }
}

void Game::initWeather()
{
    weatherParticles.clear();
    for (int i = 0; i < 22; ++i) {
        spawnWeatherParticle(true);
    }
}

void Game::spawnWeatherParticle(bool randomX)
{
    const Destination &dest = currentDestination();
    auto *rng = QRandomGenerator::global();

    WeatherParticle wp;
    wp.x = randomX ? (rng->generateDouble() * WorldTour::kSceneWidth)
                   : (WorldTour::kSceneWidth + 10.0 + rng->generateDouble() * 40.0);
    wp.y = rng->generateDouble() * WorldTour::kSceneHeight;
    wp.rot = rng->generateDouble() * 360.0;
    wp.vrot = (rng->generateDouble() - 0.5) * 4.2;
    wp.sway = rng->generateDouble() * 6.28;

    switch (dest.particle) {
    case ParticleKind::Sakura:
        wp.vx = -(1.4 + rng->generateDouble() * 1.3);
        wp.vy = 0.7 + rng->generateDouble() * 0.9;
        wp.size = 5.0 + rng->generateDouble() * 4.0;
        wp.color = QColor(255, 198, 218, 210);
        break;
    case ParticleKind::Tulip:
        wp.vx = -(1.3 + rng->generateDouble() * 1.1);
        wp.vy = 0.5 + rng->generateDouble() * 0.8;
        wp.size = 5.0 + rng->generateDouble() * 3.5;
        wp.color = (rng->bounded(2) == 0) ? QColor(252, 165, 165, 200) : QColor(253, 224, 71, 200);
        break;
    case ParticleKind::Leaf:
    case ParticleKind::Maple:
        wp.vx = -(1.8 + rng->generateDouble() * 1.4);
        wp.vy = 0.9 + rng->generateDouble() * 1.0;
        wp.size = 6.0 + rng->generateDouble() * 4.5;
        wp.color = (dest.particle == ParticleKind::Maple) ? QColor(220, 76, 56, 210) : QColor(234, 152, 68, 210);
        break;
    case ParticleKind::Snow:
        wp.vx = -(0.9 + rng->generateDouble() * 1.0);
        wp.vy = 0.9 + rng->generateDouble() * 1.1;
        wp.size = 3.2 + rng->generateDouble() * 3.5;
        wp.color = QColor(255, 255, 255, 215);
        break;
    case ParticleKind::Mote:
    case ParticleKind::Glint:
        wp.vx = -(0.9 + rng->generateDouble() * 0.9);
        wp.vy = (rng->generateDouble() - 0.5) * 0.5;
        wp.size = 2.8 + rng->generateDouble() * 2.8;
        wp.color = (dest.particle == ParticleKind::Glint) ? QColor(224, 247, 255, 185) : QColor(255, 240, 178, 185);
        break;
    }

    weatherParticles.push_back(wp);
}

void Game::updateWeatherAndVfx()
{
    for (int i = weatherParticles.size() - 1; i >= 0; --i) {
        WeatherParticle &p = weatherParticles[i];
        p.x += p.vx;
        p.y += p.vy + std::sin(tickCount * 0.04 + p.sway) * 0.32;
        p.rot += p.vrot;
        if (p.x < -25.0 || p.y > WorldTour::kSceneHeight + 25.0 || p.y < -30.0) {
            weatherParticles.removeAt(i);
            spawnWeatherParticle(false);
        }
    }

    for (int i = windArcs.size() - 1; i >= 0; --i) {
        windArcs[i].x -= 3.2;
        windArcs[i].radius += 0.9;
        windArcs[i].life -= 1.0;
        if (windArcs[i].life <= 0.0) {
            windArcs.removeAt(i);
        }
    }

    for (int i = shieldSparks.size() - 1; i >= 0; --i) {
        shieldSparks[i].x += shieldSparks[i].vx;
        shieldSparks[i].y += shieldSparks[i].vy;
        shieldSparks[i].vx *= 0.94;
        shieldSparks[i].vy *= 0.94;
        --shieldSparks[i].life;
        if (shieldSparks[i].life <= 0) {
            shieldSparks.removeAt(i);
        }
    }

    for (int i = confetti.size() - 1; i >= 0; --i) {
        confetti[i].x += confetti[i].vx;
        confetti[i].y += confetti[i].vy;
        confetti[i].vy += 0.16;
        --confetti[i].life;
        if (confetti[i].life <= 0) {
            confetti.removeAt(i);
        }
    }

    if (countryBanner.timer > 0) {
        --countryBanner.timer;
    }
    if (achievementToast.timer > 0) {
        --achievementToast.timer;
    }
}

void Game::spawnVictoryConfetti()
{
    const QList<QColor> palette = {
        QColor(244, 114, 182), QColor(251, 191, 36), QColor(96, 165, 250),
        QColor(52, 211, 153), QColor(192, 132, 252)
    };
    auto *rng = QRandomGenerator::global();
    for (int i = 0; i < 65; ++i) {
        confetti.push_back({
            WorldTour::kSceneWidth * 0.5 + (rng->generateDouble() - 0.5) * 320.0,
            180.0 + (rng->generateDouble() - 0.5) * 120.0,
            (rng->generateDouble() - 0.5) * 8.0,
            -3.0 - rng->generateDouble() * 5.5,
            120,
            120,
            palette[rng->bounded(palette.size())]
        });
    }
}

void Game::unlockAchievementWithToast(const QString &achievementId)
{
    if (!scoreBoard.unlockAchievement(achievementId)) {
        return;
    }
    for (const AchievementDef &def : WorldTour::achievements()) {
        if (def.id == achievementId) {
            achievementToast = {
                QStringLiteral("🏆 成就解锁 · ") + def.icon + QStringLiteral(" ") + def.name,
                def.description,
                160
            };
            break;
        }
    }
}

void Game::checkRunAchievements(bool completedJourney)
{
    if (runFlaps >= 100) {
        unlockAchievementWithToast(QStringLiteral("e_flaps"));
    }

    if (mode == GameMode::Endless) {
        if (scoreBoard.current() >= 24) {
            unlockAchievementWithToast(QStringLiteral("e_year1"));
        }
        if (scoreBoard.current() >= 40) {
            unlockAchievementWithToast(QStringLiteral("e_40"));
        }
        if (scoreBoard.current() >= 56) {
            unlockAchievementWithToast(QStringLiteral("e_all8"));
        }
    } else if (completedJourney) {
        if (mode == GameMode::RouteA) {
            unlockAchievementWithToast(QStringLiteral("j_routeA"));
        } else if (mode == GameMode::RouteB) {
            unlockAchievementWithToast(QStringLiteral("j_routeB"));
        }
        if (!usedShieldHitInRun) {
            unlockAchievementWithToast(QStringLiteral("j_nohit"));
        }
        if (!pickedStarInRun) {
            unlockAchievementWithToast(QStringLiteral("j_nostar"));
        }
    }
}

void Game::gameLoop()
{
    if (state == GameState::Paused) {
        return;
    }

    ++tickCount;
    updateWeatherAndVfx();

    if (shieldActive && shieldTimer.elapsed() >= kShieldDurationMs) {
        shieldActive = false;
    }
    if (shieldImpactActive && shieldImpactTimer.elapsed() >= kShieldImpactDurationMs) {
        shieldImpactActive = false;
    }

    if (state == GameState::Ready) {
        // Gentle constant-velocity preview pan on title screen
        bgPan += 0.00055;
        if (bgPan > 1.0) {
            bgPan = 0.0;
        }
        bird->updateIdleBob(tickCount);
        viewport()->update();
        return;
    }

    if (state != GameState::Running) {
        viewport()->update();
        return;
    }

    // Active running loop
    const auto profile = DifficultyController::profileForScore(scoreBoard.current());

    if (cloudTrans.active) {
        updateCountryTransition();
    } else {
        // Strictly constant-velocity unidirectional 1.34x cinema pan across current country
        const qreal panSpeed = 0.00072 + (profile.speed - 4.40) * 0.00014;
        bgPan = std::min<qreal>(1.0, bgPan + panSpeed);

        const int horizDir = (rightHeld ? 1 : 0) - (leftHeld ? 1 : 0);
        bird->setHorizontalInput(horizDir);
        bird->updatePosition();

        // Spawn next obstacle on spacing cadence (with pre-season cutoff inside spawnObstacle)
        if (pipes.isEmpty() || pipes.last()->centerX() <= (WorldTour::kSceneWidth - kObstacleSpacing)) {
            spawnObstacle(WorldTour::kSceneWidth + 130.0);
        }

        // Move obstacles & score
        const qreal birdCenterX = bird->x() + Bird::kSpriteSize * 0.5;
        for (int i = pipes.size() - 1; i >= 0; --i) {
            Pipe *pipe = pipes[i];
            pipe->movePipe(profile.speed, tickCount);

            if (!pipe->isPassed && pipe->centerX() < birdCenterX) {
                pipe->isPassed = true;
                scoreBoard.addPoint();
                audio.playScore();

                // Check mid-run endless achievements
                checkRunAchievements(false);

                const int targetDest = destinationIndexForScore(scoreBoard.current());
                if (targetDest != destToIdx) {
                    startCountryTransition(targetDest, true);
                } else if ((mode == GameMode::RouteA || mode == GameMode::RouteB) &&
                           scoreBoard.current() >= WorldTour::kJourneyGoal &&
                           !finishArch.active) {
                    finishArch = { true, WorldTour::kSceneWidth + 110.0, false };
                }
            }

            if (pipe->isOffScreen()) {
                scene->removeItem(pipe);
                delete pipe;
                pipes.removeAt(i);
            }
        }

        // Move Journey Finish Arch
        if (finishArch.active) {
            finishArch.x -= profile.speed;
            if (!finishArch.crossed && finishArch.x <= birdCenterX) {
                finishArch.crossed = true;
                finishRun(true);
                return;
            }
        }

        handleCollisions();
    }

    viewport()->update();
}

void Game::drawCinemaBackground(QPainter *painter, const QPixmap &pix, qreal panT, qreal zoom, qreal liftY) const
{
    if (pix.isNull()) {
        return;
    }
    const qreal W = WorldTour::kSceneWidth;
    const qreal H = WorldTour::kSceneHeight;
    const qreal drawW = W * zoom;
    const qreal drawH = H * zoom;
    const qreal maxPanX = std::max<qreal>(0.0, drawW - W);
    const qreal clampedPan = std::clamp<qreal>(panT, 0.0, 1.0);
    const qreal dx = -clampedPan * maxPanX;
    const qreal dy = -((drawH - H) * 0.5) + liftY;

    painter->drawPixmap(QRectF(dx, dy, drawW, drawH), pix, QRectF(pix.rect()));
}

void Game::drawPhysicalCloudCurtain(QPainter *painter, qreal centerY) const
{
    const qreal W = WorldTour::kSceneWidth;
    const qreal H = WorldTour::kSceneHeight;
    const qreal bandH = H * 1.48;
    const qreal topY = centerY - bandH * 0.5;

    // 100% opaque watercolor cumulus deck in the center so background swaps happen cleanly behind it
    QLinearGradient deckGrad(0, topY, 0, topY + bandH);
    deckGrad.setColorAt(0.00, QColor(255, 253, 248, 0));
    deckGrad.setColorAt(0.18, QColor(255, 252, 246, 245));
    deckGrad.setColorAt(0.50, QColor(252, 249, 242, 255));
    deckGrad.setColorAt(0.82, QColor(246, 242, 234, 245));
    deckGrad.setColorAt(1.00, QColor(242, 238, 230, 0));
    painter->fillRect(QRectF(0, topY, W, bandH), deckGrad);

    // Sculpted overlapping cumulus puffs along top & bottom rims
    const QPixmap &cloudLg = images.value(QStringLiteral("cloud_lg"));
    const QPixmap &cloudMd = images.value(QStringLiteral("cloud_md"));
    if (!cloudLg.isNull() && !cloudMd.isNull()) {
        for (int i = -1; i <= 5; ++i) {
            const qreal px = i * 210.0 + std::sin(tickCount * 0.02 + i) * 14.0;
            painter->drawPixmap(QRectF(px - 60.0, topY + 28.0, 320.0, 180.0), cloudLg, QRectF(cloudLg.rect()));
            painter->drawPixmap(QRectF(px - 20.0, topY + bandH - 210.0, 290.0, 164.0), cloudMd, QRectF(cloudMd.rect()));
        }
    }
}

void Game::drawFinishArch(QPainter *painter) const
{
    if (!finishArch.active) {
        return;
    }
    painter->save();
    const qreal x = finishArch.x;
    const qreal H = WorldTour::kSceneHeight;

    // Twin warm wooden pillars + celebratory ribbon banner
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(138, 92, 58, 235));
    painter->drawRoundedRect(QRectF(x - 12.0, 74.0, 24.0, H - 74.0), 6.0, 6.0);

    QLinearGradient ribbon(x - 42.0, 64.0, x + 42.0, 118.0);
    ribbon.setColorAt(0.0, QColor(244, 114, 182, 235));
    ribbon.setColorAt(0.5, QColor(251, 191, 36, 240));
    ribbon.setColorAt(1.0, QColor(52, 211, 153, 235));
    painter->setBrush(ribbon);
    painter->drawRoundedRect(QRectF(x - 52.0, 56.0, 104.0, 40.0), 12.0, 12.0);

    painter->setPen(QColor(255, 255, 255));
    QFont f = painter->font();
    f.setBold(true);
    f.setPointSize(11);
    painter->setFont(f);
    painter->drawText(QRectF(x - 52.0, 56.0, 104.0, 40.0), Qt::AlignCenter, QStringLiteral("🏁 终点"));
    painter->restore();
}

void Game::drawBackground(QPainter *painter, const QRectF & /*rect*/)
{
    painter->save();
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    // Optional shield impact screen shake
    if (shieldImpactActive && shieldImpactTimer.elapsed() < kShieldShakeDurationMs) {
        auto *rng = QRandomGenerator::global();
        const qreal sx = (rng->generateDouble() - 0.5) * 2.0 * kShieldShakePixels;
        const qreal sy = (rng->generateDouble() - 0.5) * 2.0 * kShieldShakePixels;
        painter->translate(sx, sy);
    }

    const auto &dests = WorldTour::destinations();
    const Destination &cur = currentDestination();

    if (cloudTrans.active) {
        if (cloudTrans.stage == TransitionStage::OldCountry) {
            drawCinemaBackground(painter, images.value(dests[cloudTrans.fromIdx].bgKey), bgPanFrom, camZoom, camLiftY);
        } else if (cloudTrans.stage == TransitionStage::HighAltitudeSky) {
            drawCinemaBackground(painter, images.value(cloudTrans.skyKey), cloudTrans.skyPan, camZoom, camLiftY);
        } else {
            drawCinemaBackground(painter, images.value(dests[cloudTrans.toIdx].bgKey), 0.0, camZoom, camLiftY);
        }
    } else {
        drawCinemaBackground(painter, images.value(cur.bgKey), bgPan, camZoom, camLiftY);

        // Climate foreshadowing on the right sky edge during the final 2 trees of a country leg
        if (state == GameState::Running && legSpawned >= legLength() - 2) {
            const int nextIdx = (mode == GameMode::RouteA)
                                    ? std::min(3, destToIdx + 1)
                                    : (mode == GameMode::RouteB)
                                          ? std::min(7, destToIdx + 1)
                                          : (destToIdx + 1) % dests.size();
            if (nextIdx != destToIdx) {
                const Destination &nextDest = dests[nextIdx];
                QLinearGradient foreGrad(WorldTour::kSceneWidth * 0.55, 0, WorldTour::kSceneWidth, 0);
                foreGrad.setColorAt(0.0, QColor(255, 255, 255, 0));
                foreGrad.setColorAt(1.0, nextDest.beamColor);
                painter->fillRect(QRectF(WorldTour::kSceneWidth * 0.55, 0, WorldTour::kSceneWidth * 0.45, WorldTour::kSceneHeight),
                                  foreGrad);
            }
        }
    }

    // Gentle atmospheric cel-separation haze
    painter->fillRect(QRectF(0, 0, WorldTour::kSceneWidth, WorldTour::kSceneHeight), cur.hazeColor);

    // Diagonal sunlight beam
    QLinearGradient beamGrad(WorldTour::kSceneWidth * 0.78, 0, WorldTour::kSceneWidth * 0.34, WorldTour::kSceneHeight * 0.85);
    beamGrad.setColorAt(0.0, cur.beamColor);
    beamGrad.setColorAt(0.6, QColor(255, 250, 235, 10));
    beamGrad.setColorAt(1.0, QColor(255, 250, 235, 0));
    QPainterPath beamPath;
    beamPath.moveTo(WorldTour::kSceneWidth * 0.62, 0);
    beamPath.lineTo(WorldTour::kSceneWidth * 0.96, 0);
    beamPath.lineTo(WorldTour::kSceneWidth * 0.56, WorldTour::kSceneHeight);
    beamPath.lineTo(WorldTour::kSceneWidth * 0.22, WorldTour::kSceneHeight);
    beamPath.closeSubpath();
    painter->fillPath(beamPath, beamGrad);

    drawFinishArch(painter);
    painter->restore();
}

void Game::drawForeground(QPainter *painter, const QRectF & /*rect*/)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // 1. Wingbeat wind-arc swirls
    for (const WindArc &arc : windArcs) {
        const qreal alpha = std::clamp<qreal>(arc.life / arc.maxLife, 0.0, 1.0);
        painter->setPen(QPen(QColor(255, 253, 245, static_cast<int>(185 * alpha)), 2.2, Qt::SolidLine, Qt::RoundCap));
        painter->setBrush(Qt::NoBrush);
        painter->drawArc(QRectF(arc.x - arc.radius, arc.y - arc.radius * 0.65, arc.radius * 2.0, arc.radius * 1.3),
                         35 * 16, 120 * 16);
    }

    // 2. Active Shield Aura around Bird
    if (shieldActive) {
        const qreal remaining = std::max<qreal>(0.0, 1.0 - static_cast<qreal>(shieldTimer.elapsed()) / kShieldDurationMs);
        const QPointF center = bird->pos() + QPointF(Bird::kSpriteSize * 0.5, Bird::kSpriteSize * 0.5);
        const qreal radius = 44.0 + std::sin(tickCount * 0.16) * 2.5;
        QRadialGradient aura(center, radius);
        aura.setColorAt(0.55, QColor(254, 240, 138, 18));
        aura.setColorAt(0.88, QColor(253, 224, 71, static_cast<int>(115 * remaining + 40)));
        aura.setColorAt(1.00, QColor(255, 255, 255, 0));
        painter->setBrush(aura);
        painter->setPen(QPen(QColor(254, 240, 138, 210), 2.2));
        painter->drawEllipse(center, radius, radius);
    }

    // 3. Shield impact ripple & sparks & brief white flash
    if (shieldImpactActive) {
        const qreal t = std::clamp<qreal>(static_cast<qreal>(shieldImpactTimer.elapsed()) / kShieldImpactDurationMs, 0.0, 1.0);
        const qreal r = 34.0 + t * (44.0 * kShieldRippleScale);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(QColor(254, 240, 138, static_cast<int>((1.0 - t) * 220)), 3.0));
        painter->drawEllipse(shieldImpactCenter, r, r);

        if (shieldImpactTimer.elapsed() < kShieldFlashDurationMs) {
            painter->fillRect(QRectF(0, 0, WorldTour::kSceneWidth, WorldTour::kSceneHeight), QColor(255, 252, 235, 70));
        }
    }

    for (const SparkParticle &sp : shieldSparks) {
        const qreal a = std::clamp<qreal>(static_cast<qreal>(sp.life) / sp.maxLife, 0.0, 1.0);
        QColor c = sp.color;
        c.setAlpha(static_cast<int>(230 * a));
        painter->setPen(Qt::NoPen);
        painter->setBrush(c);
        painter->drawEllipse(QPointF(sp.x, sp.y), 3.4 * a + 1.0, 3.4 * a + 1.0);
    }

    // 4. Seasonal Weather Particles
    for (const WeatherParticle &wp : weatherParticles) {
        painter->save();
        painter->translate(wp.x, wp.y);
        painter->rotate(wp.rot);
        painter->setPen(Qt::NoPen);
        painter->setBrush(wp.color);
        painter->drawEllipse(QRectF(-wp.size * 0.5, -wp.size * 0.35, wp.size, wp.size * 0.7));
        painter->restore();
    }

    // 5. Physical Cloud-Curtain Sweep during 3-phase transition
    if (cloudTrans.active && cloudTrans.curtainVisible) {
        drawPhysicalCloudCurtain(painter, cloudTrans.curtainY);
    }

    // 6. Victory Confetti
    for (const SparkParticle &c : confetti) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(c.color);
        painter->drawRoundedRect(QRectF(c.x, c.y, 7.0, 4.5), 1.5, 1.5);
    }

    // 7. Top Center HUD Pill (Destination + Score + Best)
    const Destination &dest = currentDestination();
    const QRectF hudRect(245.0, 10.0, 446.0, 34.0);
    painter->setPen(QPen(QColor(154, 134, 104, 150), 1.2));
    painter->setBrush(QColor(255, 251, 242, 215));
    painter->drawRoundedRect(hudRect, 16.0, 16.0);

    QFont hudFont = painter->font();
    hudFont.setPointSize(11);
    hudFont.setBold(true);
    painter->setFont(hudFont);
    painter->setPen(QColor(58, 50, 40));

    const QString scoreText = (mode == GameMode::Endless)
                                  ? QStringLiteral("%1  |  得分 %2  |  最高 %3")
                                        .arg(dest.shortLabel)
                                        .arg(scoreBoard.current())
                                        .arg(scoreBoard.best())
                                  : QStringLiteral("%1  |  进度 %2/%3  |  最高 %4")
                                        .arg(dest.shortLabel)
                                        .arg(scoreBoard.current())
                                        .arg(WorldTour::kJourneyGoal)
                                        .arg(scoreBoard.best());
    painter->drawText(hudRect, Qt::AlignCenter, scoreText);

    // 8. Country Arrival Banner
    if (countryBanner.timer > 0) {
        const qreal alpha = std::min<qreal>(1.0, countryBanner.timer / 28.0);
        const QRectF bRect(WorldTour::kSceneWidth * 0.5 - 175.0, 62.0, 350.0, 60.0);
        painter->setPen(QPen(QColor(170, 146, 110, static_cast<int>(180 * alpha)), 1.5));
        painter->setBrush(QColor(255, 252, 245, static_cast<int>(228 * alpha)));
        painter->drawRoundedRect(bRect, 16.0, 16.0);

        QFont tf = painter->font();
        tf.setPointSize(14);
        tf.setBold(true);
        painter->setFont(tf);
        painter->setPen(QColor(52, 46, 38, static_cast<int>(255 * alpha)));
        painter->drawText(QRectF(bRect.x(), bRect.y() + 6.0, bRect.width(), 28.0), Qt::AlignCenter, countryBanner.title);

        tf.setPointSize(10);
        tf.setBold(false);
        painter->setFont(tf);
        painter->setPen(QColor(112, 98, 82, static_cast<int>(240 * alpha)));
        painter->drawText(QRectF(bRect.x(), bRect.y() + 33.0, bRect.width(), 22.0), Qt::AlignCenter, countryBanner.subtitle);
    }

    // 9. Achievement Unlock Toast (bottom right)
    if (achievementToast.timer > 0) {
        const qreal alpha = std::min<qreal>(1.0, achievementToast.timer / 28.0);
        const QRectF tRect(WorldTour::kSceneWidth - 324.0, WorldTour::kSceneHeight - 76.0, 308.0, 60.0);
        painter->setPen(QPen(QColor(217, 155, 56, static_cast<int>(220 * alpha)), 1.6));
        painter->setBrush(QColor(46, 56, 48, static_cast<int>(232 * alpha)));
        painter->drawRoundedRect(tRect, 14.0, 14.0);

        QFont af = painter->font();
        af.setPointSize(10);
        af.setBold(true);
        painter->setFont(af);
        painter->setPen(QColor(254, 240, 138, static_cast<int>(255 * alpha)));
        painter->drawText(QRectF(tRect.x() + 12.0, tRect.y() + 8.0, tRect.width() - 24.0, 22.0),
                          Qt::AlignVCenter | Qt::AlignLeft, achievementToast.title);

        af.setPointSize(9);
        af.setBold(false);
        painter->setFont(af);
        painter->setPen(QColor(242, 244, 240, static_cast<int>(235 * alpha)));
        painter->drawText(QRectF(tRect.x() + 12.0, tRect.y() + 32.0, tRect.width() - 24.0, 20.0),
                          Qt::AlignVCenter | Qt::AlignLeft, achievementToast.subtitle);
    }

    // 10. Ready / Paused / GameOver / Victory / Achievements Overlays
    drawOverlayCards(painter);
    painter->restore();
}

void Game::drawOverlayCards(QPainter *painter) const
{
    const qreal W = WorldTour::kSceneWidth;
    const qreal H = WorldTour::kSceneHeight;

    if (showAchievementsPanel) {
        painter->fillRect(QRectF(0, 0, W, H), QColor(28, 34, 30, 145));
        const QRectF card(W * 0.5 - 310.0, 66.0, 620.0, 424.0);
        painter->setPen(QPen(QColor(178, 156, 122), 2.0));
        painter->setBrush(QColor(255, 252, 244, 246));
        painter->drawRoundedRect(card, 20.0, 20.0);

        QFont f = painter->font();
        f.setPointSize(15);
        f.setBold(true);
        painter->setFont(f);
        painter->setPen(QColor(54, 48, 40));
        painter->drawText(QRectF(card.x(), card.y() + 14.0, card.width(), 32.0),
                          Qt::AlignCenter,
                          QStringLiteral("🏅 环球旅行成就（%1 / %2）")
                              .arg(scoreBoard.unlockedAchievementCount())
                              .arg(WorldTour::achievements().size()));

        const auto &achs = WorldTour::achievements();
        for (int i = 0; i < achs.size(); ++i) {
            const int col = i % 2;
            const int row = i / 2;
            const QRectF cell(card.x() + 22.0 + col * 294.0, card.y() + 62.0 + row * 82.0, 282.0, 70.0);
            const bool unlocked = scoreBoard.isAchievementUnlocked(achs[i].id);

            painter->setPen(QPen(unlocked ? QColor(88, 138, 108) : QColor(200, 192, 178), 1.4));
            painter->setBrush(unlocked ? QColor(238, 248, 240) : QColor(246, 243, 236));
            painter->drawRoundedRect(cell, 12.0, 12.0);

            f.setPointSize(11);
            f.setBold(true);
            painter->setFont(f);
            painter->setPen(unlocked ? QColor(42, 74, 58) : QColor(126, 118, 108));
            painter->drawText(QRectF(cell.x() + 12.0, cell.y() + 8.0, cell.width() - 24.0, 24.0),
                              Qt::AlignVCenter | Qt::AlignLeft,
                              QStringLiteral("%1 %2 %3")
                                  .arg(achs[i].icon, achs[i].name, unlocked ? QStringLiteral("✓") : QString()));

            f.setPointSize(9);
            f.setBold(false);
            painter->setFont(f);
            painter->setPen(QColor(110, 102, 92));
            painter->drawText(QRectF(cell.x() + 12.0, cell.y() + 34.0, cell.width() - 24.0, 28.0),
                              Qt::AlignTop | Qt::AlignLeft | Qt::TextWordWrap, achs[i].description);
        }

        f.setPointSize(10);
        painter->setFont(f);
        painter->setPen(QColor(128, 114, 96));
        painter->drawText(QRectF(card.x(), card.bottom() - 32.0, card.width(), 24.0),
                          Qt::AlignCenter, QStringLiteral("再次点击“成就”按钮或按 Esc 关闭"));
        return;
    }

    if (state == GameState::Ready) {
        const QRectF card(W * 0.5 - 235.0, H - 142.0, 470.0, 114.0);
        painter->setPen(QPen(QColor(168, 146, 114, 190), 1.6));
        painter->setBrush(QColor(255, 252, 244, 224));
        painter->drawRoundedRect(card, 18.0, 18.0);

        QFont f = painter->font();
        f.setPointSize(15);
        f.setBold(true);
        painter->setFont(f);
        painter->setPen(QColor(54, 48, 40));
        painter->drawText(QRectF(card.x(), card.y() + 12.0, card.width(), 30.0),
                          Qt::AlignCenter,
                          QStringLiteral("吉卜力四季环球旅行 · %1").arg(WorldTour::modeDisplayName(mode)));

        f.setPointSize(10);
        f.setBold(false);
        painter->setFont(f);
        painter->setPen(QColor(92, 82, 70));
        painter->drawText(QRectF(card.x(), card.y() + 46.0, card.width(), 26.0),
                          Qt::AlignCenter,
                          QStringLiteral("按 空格 / ↑ / W / 点击 起飞  ·  A / D 或 ← / → 水平微调"));

        painter->setPen(QColor(120, 108, 92));
        painter->drawText(QRectF(card.x(), card.y() + 74.0, card.width(), 24.0),
                          Qt::AlignCenter,
                          QStringLiteral("P 暂停  ·  C 切换羽色  ·  M 静音  ·  1/2/3 切换航线"));
    } else if (state == GameState::Paused) {
        painter->fillRect(QRectF(0, 0, W, H), QColor(24, 30, 28, 110));
        const QRectF card(W * 0.5 - 170.0, H * 0.5 - 64.0, 340.0, 128.0);
        painter->setPen(QPen(QColor(178, 156, 122), 1.8));
        painter->setBrush(QColor(255, 252, 244, 240));
        painter->drawRoundedRect(card, 18.0, 18.0);

        QFont f = painter->font();
        f.setPointSize(17);
        f.setBold(true);
        painter->setFont(f);
        painter->setPen(QColor(54, 48, 40));
        painter->drawText(QRectF(card.x(), card.y() + 24.0, card.width(), 34.0), Qt::AlignCenter, QStringLiteral("旅途小憩"));

        f.setPointSize(11);
        f.setBold(false);
        painter->setFont(f);
        painter->setPen(QColor(102, 92, 78));
        painter->drawText(QRectF(card.x(), card.y() + 70.0, card.width(), 28.0), Qt::AlignCenter, QStringLiteral("按 P 或 空格 继续飞行"));
    } else if (state == GameState::GameOver || state == GameState::Victory) {
        painter->fillRect(QRectF(0, 0, W, H), QColor(24, 30, 28, 118));
        const QRectF card(W * 0.5 - 210.0, H * 0.5 - 104.0, 420.0, 208.0);
        painter->setPen(QPen(state == GameState::Victory ? QColor(217, 155, 56) : QColor(178, 156, 122), 2.0));
        painter->setBrush(QColor(255, 252, 244, 244));
        painter->drawRoundedRect(card, 20.0, 20.0);

        QFont f = painter->font();
        f.setPointSize(18);
        f.setBold(true);
        painter->setFont(f);
        painter->setPen(state == GameState::Victory ? QColor(180, 112, 22) : QColor(56, 48, 40));
        painter->drawText(QRectF(card.x(), card.y() + 20.0, card.width(), 36.0),
                          Qt::AlignCenter,
                          state == GameState::Victory ? QStringLiteral("🎉 抵达环球终点！") : QStringLiteral("旅途暂歇"));

        f.setPointSize(12);
        f.setBold(true);
        painter->setFont(f);
        painter->setPen(QColor(72, 64, 54));
        painter->drawText(QRectF(card.x(), card.y() + 68.0, card.width(), 28.0),
                          Qt::AlignCenter,
                          QStringLiteral("本局得分：%1   ·   最佳纪录：%2%3")
                              .arg(scoreBoard.current())
                              .arg(scoreBoard.best())
                              .arg(isNewRecordInRun ? QStringLiteral("  ✨新纪录") : QString()));

        f.setPointSize(10);
        f.setBold(false);
        painter->setFont(f);
        painter->setPen(QColor(108, 96, 82));
        painter->drawText(QRectF(card.x(), card.y() + 106.0, card.width(), 24.0),
                          Qt::AlignCenter,
                          QStringLiteral("当前停留：%1（%2）")
                              .arg(currentDestination().title, currentDestination().subtitle));

        painter->setPen(QColor(79, 119, 102));
        f.setBold(true);
        painter->setFont(f);
        painter->drawText(QRectF(card.x(), card.y() + 150.0, card.width(), 28.0),
                          Qt::AlignCenter, QStringLiteral("按 空格 / R / 点击 再次启程"));
    }
}

void Game::keyPressEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat()) {
        return;
    }

    switch (event->key()) {
    case Qt::Key_Escape:
        if (showAchievementsPanel) {
            showAchievementsPanel = false;
            updateToolbarState();
            viewport()->update();
            return;
        }
        break;
    case Qt::Key_1:
        switchToRouteA();
        return;
    case Qt::Key_2:
        switchToRouteB();
        return;
    case Qt::Key_3:
        switchToEndless();
        return;
    case Qt::Key_C:
        cycleSkin();
        return;
    case Qt::Key_M:
        toggleMute();
        return;
    case Qt::Key_T:
        toggleAchievementsOverlay();
        return;
    case Qt::Key_P:
        togglePause();
        return;
    case Qt::Key_R:
        resetToReady(mode);
        return;
    case Qt::Key_A:
    case Qt::Key_Left:
        leftHeld = true;
        return;
    case Qt::Key_D:
    case Qt::Key_Right:
        rightHeld = true;
        return;
    case Qt::Key_Space:
    case Qt::Key_Up:
    case Qt::Key_W:
        if (showAchievementsPanel) {
            showAchievementsPanel = false;
            updateToolbarState();
        }
        if (state == GameState::Ready) {
            startRun();
        } else if (state == GameState::Paused) {
            state = GameState::Running;
        } else if (state == GameState::Running) {
            if (!cloudTrans.active) {
                bird->flap();
                ++runFlaps;
                audio.playFlap();
                windArcs.push_back({ bird->x() + 10.0, bird->y() + 44.0, 14.0, 14.0, 16.0 });
                if (runFlaps >= 100) {
                    unlockAchievementWithToast(QStringLiteral("e_flaps"));
                }
            }
        } else if (state == GameState::GameOver || state == GameState::Victory) {
            if (gameOverTimer.elapsed() >= kGameOverInputLockMs) {
                startRun();
            }
        }
        return;
    default:
        break;
    }

    QGraphicsView::keyPressEvent(event);
}

void Game::keyReleaseEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat()) {
        return;
    }
    if (event->key() == Qt::Key_A || event->key() == Qt::Key_Left) {
        leftHeld = false;
    } else if (event->key() == Qt::Key_D || event->key() == Qt::Key_Right) {
        rightHeld = false;
    }
    QGraphicsView::keyReleaseEvent(event);
}

void Game::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        if (showAchievementsPanel) {
            showAchievementsPanel = false;
            updateToolbarState();
            viewport()->update();
            return;
        }
        if (state == GameState::Ready) {
            startRun();
        } else if (state == GameState::Paused) {
            state = GameState::Running;
        } else if (state == GameState::Running) {
            if (!cloudTrans.active) {
                bird->flap();
                ++runFlaps;
                audio.playFlap();
                windArcs.push_back({ bird->x() + 10.0, bird->y() + 44.0, 14.0, 14.0, 16.0 });
                if (runFlaps >= 100) {
                    unlockAchievementWithToast(QStringLiteral("e_flaps"));
                }
            }
        } else if (state == GameState::GameOver || state == GameState::Victory) {
            if (gameOverTimer.elapsed() >= kGameOverInputLockMs) {
                startRun();
            }
        }
    }
    QGraphicsView::mousePressEvent(event);
}

void Game::switchToRouteA()
{
    resetToReady(GameMode::RouteA);
}

void Game::switchToRouteB()
{
    resetToReady(GameMode::RouteB);
}

void Game::switchToEndless()
{
    resetToReady(GameMode::Endless);
}

void Game::cycleSkin()
{
    const auto &list = WorldTour::skins();
    const int nextIdx = (WorldTour::skinIndexById(scoreBoard.selectedSkinId()) + 1) % list.size();
    const BirdSkin &skin = list[nextIdx];
    scoreBoard.setSelectedSkinId(skin.id);
    bird->setSkinFrames(images.value(skin.upKey), images.value(skin.midKey), images.value(skin.downKey));
    updateToolbarState();
    viewport()->update();
}

void Game::toggleAchievementsOverlay()
{
    showAchievementsPanel = !showAchievementsPanel;
    if (showAchievementsPanel && state == GameState::Running) {
        state = GameState::Paused;
    }
    updateToolbarState();
    viewport()->update();
}

void Game::toggleMute()
{
    audio.setMuted(!audio.isMuted());
    updateToolbarState();
}

void Game::togglePause()
{
    if (state == GameState::Running) {
        state = GameState::Paused;
        viewport()->update();
    } else if (state == GameState::Paused) {
        state = GameState::Running;
        viewport()->update();
    }
}
