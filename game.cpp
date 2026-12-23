#include "game.h"
#include "audio.h"
#include "difficulty.h"

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QFrame>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QIcon>
#include <QKeyEvent>
#include <QMessageBox>
#include <QPen>
#include <QRandomGenerator>
#include <QShowEvent>
#include <QStringList>
#include <QTransform>
#include <QtMath>

namespace {
constexpr int kSceneWidth = 400;
constexpr int kSceneHeight = 600;
constexpr int kFrameMs = 20;
constexpr int kGameOverInputLockMs = 300;
constexpr int kGameOverOverlayAlpha = 110;
constexpr int kPipeWidth = 50;
constexpr int kScoreX = 10;
constexpr int kScoreY = 10;
constexpr int kFirstPowerUpPipe = 4;
constexpr int kPowerUpMinInterval = 16;
constexpr int kPowerUpMaxInterval = 24;
constexpr qint64 kShieldDurationMs = 4000;
constexpr qint64 kShieldImpactDurationMs = 360;
constexpr qint64 kShieldFlashDurationMs = 70;
constexpr qint64 kShieldShakeDurationMs = 120;
constexpr int kShieldSparkTicks = 16;
constexpr qreal kShieldRippleScale = 1.45;
constexpr qreal kShieldShakePixels = 4.0;
constexpr qreal kPi = 3.14159265358979323846;

const char* const kBackgroundResource =
    ":/assets/images/background-day.png";
const char* const kBirdUpResource =
    ":/assets/images/bluebird-upflap.png";
const char* const kBirdMidResource =
    ":/assets/images/bluebird-midflap.png";
const char* const kBirdDownResource =
    ":/assets/images/bluebird-downflap.png";
const char* const kPipeResource =
    ":/assets/images/pipe-green.png";
const char* const kGameOverResource =
    ":/assets/images/gameover.png";
const char* const kPowerUpResource =
    ":/assets/images/invincibility-star.png";
const char* const kShieldResource =
    ":/assets/images/invincibility-shield.png";

void centerTextItem(QGraphicsTextItem* item, int y) {
    const int x =
        (kSceneWidth - static_cast<int>(item->boundingRect().width())) / 2;
    item->setPos(qMax(0, x), y);
}
}

Game::Game(QWidget* parent)
    : QGraphicsView(parent),
      scene(nullptr),
      scoreText(nullptr),
      titleText(nullptr),
      readyBestText(nullptr),
      readyPromptText(nullptr),
      gameOverOverlay(nullptr),
      gameOverImage(nullptr),
      gameOverScoreText(nullptr),
      gameOverBestText(nullptr),
      gameOverPromptText(nullptr),
      shieldItem(nullptr),
      shieldRippleItem(nullptr),
      shieldImpactFlash(nullptr),
      bird(nullptr),
      timer(nullptr),
      scoreBoard(nullptr),
      audioManager(nullptr),
      state(GameState::Ready),
      settled(false),
      initialized(false),
      pipesSpawned(0),
      nextPowerUpPipe(kFirstPowerUpPipe) {
    if (!loadResources()) {
        return;
    }

    initialized = true;
    scene = new QGraphicsScene(this);
    setScene(scene);

    setWindowTitle(QStringLiteral("桌面FlyBird"));
    setWindowIcon(QIcon(images.value(QString::fromLatin1(kBirdUpResource))));

    setFrameShape(QFrame::NoFrame);
    setFixedSize(kSceneWidth, kSceneHeight);
    scene->setSceneRect(0, 0, kSceneWidth, kSceneHeight);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);

    const QPixmap background =
        images.value(QString::fromLatin1(kBackgroundResource))
            .scaled(kSceneWidth, kSceneHeight, Qt::IgnoreAspectRatio);
    scene->setBackgroundBrush(QBrush(background));

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    bird = new Bird(
        images.value(QString::fromLatin1(kBirdMidResource)),
        images.value(QString::fromLatin1(kBirdUpResource)),
        images.value(QString::fromLatin1(kBirdDownResource)));
    bird->setZValue(5);
    scene->addItem(bird);

    shieldItem =
        new QGraphicsPixmapItem(images.value(QString::fromLatin1(kShieldResource)));
    shieldItem->setZValue(8);
    shieldItem->hide();
    scene->addItem(shieldItem);

    shieldRippleItem =
        new QGraphicsPixmapItem(images.value(QString::fromLatin1(kShieldResource)));
    shieldRippleItem->setZValue(9);
    shieldRippleItem->hide();
    scene->addItem(shieldRippleItem);

    shieldImpactFlash = scene->addRect(
        QRectF(0, 0, kSceneWidth, kSceneHeight),
        QPen(Qt::NoPen),
        QBrush(QColor(215, 251, 255, 90)));
    shieldImpactFlash->setZValue(15);
    shieldImpactFlash->hide();

    scoreBoard = new ScoreBoard();
    audioManager = new AudioManager(this);

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Game::gameLoop);

    scoreText = new QGraphicsTextItem();
    scoreText->setDefaultTextColor(Qt::black);
    scoreText->setFont(
        QFont(QStringLiteral("Microsoft YaHei"), 16, QFont::Bold));
    scoreText->setPos(kScoreX, kScoreY);
    scoreText->setZValue(10);
    scene->addItem(scoreText);

    titleText = new QGraphicsTextItem(QStringLiteral("桌面FlyBird"));
    titleText->setDefaultTextColor(Qt::black);
    titleText->setFont(QFont(QStringLiteral("Microsoft YaHei"), 28, QFont::Bold));
    titleText->setZValue(10);
    centerTextItem(titleText, 80);
    scene->addItem(titleText);

    readyBestText = new QGraphicsTextItem();
    readyBestText->setDefaultTextColor(Qt::black);
    readyBestText->setFont(
        QFont(QStringLiteral("Microsoft YaHei"), 16, QFont::Bold));
    readyBestText->setZValue(10);
    scene->addItem(readyBestText);

    readyPromptText =
        new QGraphicsTextItem(QStringLiteral("按空格键开始，按Esc退出"));
    readyPromptText->setDefaultTextColor(Qt::black);
    readyPromptText->setFont(
        QFont(QStringLiteral("Microsoft YaHei"), 13, QFont::Bold));
    readyPromptText->setZValue(10);
    centerTextItem(readyPromptText, 525);
    scene->addItem(readyPromptText);

    updateScoreText();
    updateReadyBestText();
    showReadyUi();

    setFocusPolicy(Qt::StrongFocus);
}

Game::~Game() {
    if (timer != nullptr) {
        timer->stop();
    }
    clearGameOverUi();
    clearPipes();
    clearShieldEffects();
    delete scoreBoard;
}

bool Game::isInitialized() const {
    return initialized;
}

bool Game::loadResources() {
    const QList<QString> paths = {
        QString::fromLatin1(kBackgroundResource),
        QString::fromLatin1(kBirdUpResource),
        QString::fromLatin1(kBirdMidResource),
        QString::fromLatin1(kBirdDownResource),
        QString::fromLatin1(kPipeResource),
        QString::fromLatin1(kGameOverResource),
        QString::fromLatin1(kPowerUpResource),
        QString::fromLatin1(kShieldResource)
    };

    QStringList failures;
    for (const QString& path : paths) {
        QPixmap pixmap(path);
        if (pixmap.isNull()) {
            failures.append(
                QStringLiteral("%1（资源不存在或解码失败）").arg(path));
            continue;
        }
        images.insert(path, pixmap);
    }

    if (!failures.isEmpty()) {
        QMessageBox::critical(
            nullptr,
            QStringLiteral("资源加载失败"),
            failures.join(QLatin1Char('\n')));
        return false;
    }

    return true;
}

void Game::showEvent(QShowEvent* event) {
    QGraphicsView::showEvent(event);
    setFocus(Qt::ActiveWindowFocusReason);
}

void Game::keyPressEvent(QKeyEvent* event) {
    if (state == GameState::GameOver) {
        if (inputLockTimer.isValid()
            && inputLockTimer.elapsed() < kGameOverInputLockMs) {
            event->accept();
            return;
        }

        if (event->isAutoRepeat()) {
            event->accept();
            return;
        }
    }

    if (event->key() == Qt::Key_Escape) {
        timer->stop();
        event->accept();
        close();
        return;
    }

    if (event->key() == Qt::Key_Space) {
        event->accept();
        switch (state) {
        case GameState::Ready:
            startGame();
            break;
        case GameState::Running:
            bird->flap();
            audioManager->playFlap();
            break;
        case GameState::GameOver:
            restartGame();
            break;
        }
        return;
    }

    QGraphicsView::keyPressEvent(event);
}

void Game::startGame() {
    resetRound();
}

void Game::restartGame() {
    resetRound();
}

void Game::resetRound() {
    timer->stop();
    clearGameOverUi();
    clearPipes();
    clearShieldEffects();

    scoreBoard->reset();
    bird->reset();
    settled = false;
    pipesSpawned = 0;
    nextPowerUpPipe = kFirstPowerUpPipe;

    spawnPipe();
    state = GameState::Running;

    updateScoreText();
    showRunningUi();
    timer->start(kFrameMs);
}

void Game::spawnPipe() {
    const DifficultyController::Profile profile =
        DifficultyController::profileForScore(scoreBoard->current());
    const int pipeNumber = pipesSpawned + 1;
    const bool withPowerUp = pipeNumber == nextPowerUpPipe;
    if (withPowerUp) {
        nextPowerUpPipe =
            pipeNumber
            + QRandomGenerator::global()->bounded(
                kPowerUpMinInterval,
                kPowerUpMaxInterval + 1);
    }
    pipesSpawned = pipeNumber;

    Pipe* pipe =
        new Pipe(images.value(QString::fromLatin1(kPipeResource)),
                 profile.speed,
                 profile.gap,
                 withPowerUp,
                 images.value(QString::fromLatin1(kPowerUpResource)));
    pipes.append(pipe);
    scene->addItem(pipe);
}

void Game::updatePipes() {
    auto it = pipes.begin();
    while (it != pipes.end()) {
        Pipe* pipe = *it;
        if (pipe->isOffScreen()) {
            scene->removeItem(pipe);
            delete pipe;
            it = pipes.erase(it);
        } else {
            ++it;
        }
    }
}

void Game::updatePowerUpPickup() {
    for (Pipe* pipe : pipes) {
        if (!pipe->hasPowerUp()) {
            continue;
        }

        if (bird->collidesWithItem(pipe->powerUpItem())) {
            pipe->consumePowerUp();
            activateShield();
            return;
        }
    }
}

void Game::activateShield() {
    shieldTimer.start();
    shieldItem->show();
}

bool Game::isShieldActive() const {
    return shieldTimer.isValid()
           && shieldTimer.elapsed() < kShieldDurationMs;
}

void Game::triggerShieldImpact() {
    shieldImpactTimer.start();

    const QPointF center(bird->x() + 20.0, bird->y() + 20.0);
    for (int i = 0; i < 16; ++i) {
        const qreal angle = 2.0 * kPi * i / 16.0;
        const QPointF direction(qCos(angle), qSin(angle));
        const QColor color =
            (i % 2 == 0) ? QColor(244, 255, 255) : QColor(88, 223, 242);
        QGraphicsRectItem* spark = scene->addRect(
            QRectF(-2.0, -2.0, 4.0, 4.0),
            QPen(Qt::NoPen),
            QBrush(color));
        spark->setZValue(12);
        spark->setPos(center + direction * 22.0);

        ShieldSpark item;
        item.item = spark;
        item.velocity = direction * (3.0 + (i % 4) * 0.40);
        item.ticksLeft = kShieldSparkTicks;
        shieldSparks.append(item);
    }
}

void Game::updateShieldVisuals() {
    const QPointF birdCenter(bird->x() + 20.0, bird->y() + 20.0);
    const QSize shieldSize = shieldItem->pixmap().size();

    if (isShieldActive()) {
        const qint64 elapsed = shieldTimer.elapsed();
        const qint64 remaining = kShieldDurationMs - elapsed;
        qreal opacity =
            0.80 + 0.16 * (0.5 + 0.5 * qSin(elapsed / 110.0));
        if (shieldImpactTimer.isValid()
            && shieldImpactTimer.elapsed() < kShieldImpactDurationMs) {
            opacity = 1.0;
        }
        if (remaining < 500) {
            opacity *= qBound<qreal>(0.0, remaining / 500.0, 1.0);
        }

        shieldItem->show();
        shieldItem->setOpacity(qBound<qreal>(0.0, opacity, 1.0));
        shieldItem->setPos(
            birdCenter.x() - shieldSize.width() / 2.0,
            birdCenter.y() - shieldSize.height() / 2.0);
    }
    else {
        shieldItem->hide();
    }

    if (shieldImpactTimer.isValid()
        && shieldImpactTimer.elapsed() < kShieldImpactDurationMs) {
        const qreal progress =
            shieldImpactTimer.elapsed()
            / static_cast<qreal>(kShieldImpactDurationMs);
        const qreal scale =
            1.0 + (kShieldRippleScale - 1.0) * progress;

        shieldRippleItem->show();
        shieldRippleItem->setScale(scale);
        shieldRippleItem->setOpacity(1.0 - progress);
        shieldRippleItem->setPos(
            birdCenter.x() - shieldSize.width() * scale / 2.0,
            birdCenter.y() - shieldSize.height() * scale / 2.0);
    }
    else {
        shieldRippleItem->hide();
        shieldRippleItem->setScale(1.0);
        shieldRippleItem->setOpacity(1.0);
    }

    if (shieldImpactTimer.isValid()
        && shieldImpactTimer.elapsed() < kShieldFlashDurationMs) {
        const qreal progress =
            shieldImpactTimer.elapsed()
            / static_cast<qreal>(kShieldFlashDurationMs);
        shieldImpactFlash->show();
        shieldImpactFlash->setOpacity(1.0 - progress);
    }
    else {
        shieldImpactFlash->hide();
        shieldImpactFlash->setOpacity(1.0);
    }

    if (shieldImpactTimer.isValid()
        && shieldImpactTimer.elapsed() < kShieldShakeDurationMs) {
        const qreal progress =
            shieldImpactTimer.elapsed()
            / static_cast<qreal>(kShieldShakeDurationMs);
        const qreal amplitude = kShieldShakePixels * (1.0 - progress);
        const qreal direction =
            ((shieldImpactTimer.elapsed() / 20) % 2 == 0) ? 1.0 : -1.0;
        currentShakeOffset = QPointF(direction * amplitude, -0.35 * amplitude);
        setTransform(QTransform::fromTranslate(
            currentShakeOffset.x(),
            currentShakeOffset.y()));
    }
    else {
        currentShakeOffset = QPointF();
        resetTransform();
    }

    updateShieldSparks();
}

void Game::updateShieldSparks() {
    auto it = shieldSparks.begin();
    while (it != shieldSparks.end()) {
        ShieldSpark& spark = *it;
        --spark.ticksLeft;
        spark.velocity += QPointF(0.0, 0.10);
        spark.item->moveBy(spark.velocity.x(), spark.velocity.y());
        spark.item->setOpacity(
            qBound<qreal>(
                0.0,
                spark.ticksLeft / static_cast<qreal>(kShieldSparkTicks),
                1.0));

        if (spark.ticksLeft <= 0) {
            scene->removeItem(spark.item);
            delete spark.item;
            it = shieldSparks.erase(it);
        }
        else {
            ++it;
        }
    }
}

void Game::clearShieldEffects() {
    shieldTimer.invalidate();
    shieldImpactTimer.invalidate();
    currentShakeOffset = QPointF();
    resetTransform();

    if (shieldItem != nullptr) {
        shieldItem->hide();
        shieldItem->setOpacity(1.0);
    }
    if (shieldRippleItem != nullptr) {
        shieldRippleItem->hide();
        shieldRippleItem->setScale(1.0);
        shieldRippleItem->setOpacity(1.0);
    }
    if (shieldImpactFlash != nullptr) {
        shieldImpactFlash->hide();
        shieldImpactFlash->setOpacity(1.0);
    }

    for (ShieldSpark& spark : shieldSparks) {
        if (spark.item != nullptr) {
            if (spark.item->scene() != nullptr) {
                spark.item->scene()->removeItem(spark.item);
            }
            delete spark.item;
        }
    }
    shieldSparks.clear();
}

bool Game::checkCollision() {
    if (settled) {
        return false;
    }

    if (bird->isOutOfBounds()) {
        settled = true;
        return true;
    }

    const bool shieldActive = isShieldActive();
    for (Pipe* pipe : pipes) {
        if (!bird->collidesWithItem(pipe)) {
            pipe->shieldCollisionAbsorbed = false;
            continue;
        }

        if (shieldActive) {
            if (!pipe->shieldCollisionAbsorbed) {
                pipe->shieldCollisionAbsorbed = true;
                triggerShieldImpact();
            }
            continue;
        }

        if (pipe->shieldCollisionAbsorbed) {
            continue;
        }

        settled = true;
        return true;
    }

    return false;
}

void Game::finishGame() {
    if (state != GameState::Running || !settled) {
        return;
    }

    timer->stop();
    clearShieldEffects();
    const bool newRecord = scoreBoard->commitBest();
    audioManager->playHit();
    if (newRecord) {
        QTimer::singleShot(150, this, [this]() {
            audioManager->playNewRecord();
        });
    }
    state = GameState::GameOver;
    showGameOverUi();
    inputLockTimer.start();
}

void Game::gameLoop() {
    if (state != GameState::Running || settled) {
        return;
    }

    bird->updatePosition();

    if (pipes.isEmpty() || pipes.last()->x() < 200) {
        spawnPipe();
    }

    for (Pipe* pipe : pipes) {
        pipe->movePipe();
    }

    updatePipes();

    updatePowerUpPickup();

    if (checkCollision()) {
        finishGame();
        return;
    }

    bool scoredThisFrame = false;
    for (Pipe* pipe : pipes) {
        if (pipe->x() + kPipeWidth < bird->x() && !pipe->isPassed) {
            pipe->isPassed = true;
            scoreBoard->addPoint();
            scoredThisFrame = true;
        }
    }

    if (scoredThisFrame) {
        audioManager->playScore();
    }

    updateShieldVisuals();
    updateScoreText();
}

void Game::clearPipes() {
    for (Pipe* pipe : pipes) {
        if (scene != nullptr) {
            scene->removeItem(pipe);
        }
        delete pipe;
    }
    pipes.clear();
}

void Game::clearGameOverUi() {
    if (scene != nullptr) {
        if (gameOverOverlay != nullptr) {
            scene->removeItem(gameOverOverlay);
        }
        if (gameOverImage != nullptr) {
            scene->removeItem(gameOverImage);
        }
        if (gameOverScoreText != nullptr) {
            scene->removeItem(gameOverScoreText);
        }
        if (gameOverBestText != nullptr) {
            scene->removeItem(gameOverBestText);
        }
        if (gameOverPromptText != nullptr) {
            scene->removeItem(gameOverPromptText);
        }
    }

    delete gameOverOverlay;
    delete gameOverImage;
    delete gameOverScoreText;
    delete gameOverBestText;
    delete gameOverPromptText;
    gameOverOverlay = nullptr;
    gameOverImage = nullptr;
    gameOverScoreText = nullptr;
    gameOverBestText = nullptr;
    gameOverPromptText = nullptr;
}

void Game::showReadyUi() {
    scoreText->hide();
    titleText->show();
    readyBestText->show();
    readyPromptText->show();
}

void Game::showRunningUi() {
    titleText->hide();
    readyBestText->hide();
    readyPromptText->hide();
    scoreText->show();
}

void Game::showGameOverUi() {
    clearGameOverUi();
    titleText->hide();
    readyBestText->hide();
    readyPromptText->hide();
    scoreText->hide();

    gameOverOverlay = scene->addRect(
        QRectF(0, 0, kSceneWidth, kSceneHeight),
        QPen(Qt::NoPen),
        QBrush(QColor(0, 0, 0, kGameOverOverlayAlpha)));
    gameOverOverlay->setZValue(19);

    gameOverImage =
        scene->addPixmap(images.value(QString::fromLatin1(kGameOverResource)));
    gameOverImage->setZValue(20);
    const QRectF imageBounds = gameOverImage->pixmap().rect();
    gameOverImage->setPos(
        (kSceneWidth - imageBounds.width()) / 2.0,
        (kSceneHeight - imageBounds.height()) / 2.0);

    const int textY =
        static_cast<int>(gameOverImage->y() + imageBounds.height()) + 10;

    gameOverScoreText = new QGraphicsTextItem(
        QStringLiteral("本局得分：%1").arg(scoreBoard->current()));
    gameOverScoreText->setDefaultTextColor(Qt::white);
    gameOverScoreText->setFont(
        QFont(QStringLiteral("Microsoft YaHei"), 16, QFont::Bold));
    gameOverScoreText->setZValue(21);
    centerTextItem(gameOverScoreText, textY);
    scene->addItem(gameOverScoreText);

    gameOverBestText =
        new QGraphicsTextItem(QStringLiteral("最高得分：%1").arg(scoreBoard->best()));
    gameOverBestText->setDefaultTextColor(Qt::white);
    gameOverBestText->setFont(
        QFont(QStringLiteral("Microsoft YaHei"), 16, QFont::Bold));
    gameOverBestText->setZValue(21);
    centerTextItem(gameOverBestText, textY + 32);
    scene->addItem(gameOverBestText);

    gameOverPromptText =
        new QGraphicsTextItem(QStringLiteral("按空格键重新开始，按Esc退出"));
    gameOverPromptText->setDefaultTextColor(Qt::white);
    gameOverPromptText->setFont(
        QFont(QStringLiteral("Microsoft YaHei"), 12, QFont::Bold));
    gameOverPromptText->setZValue(21);
    centerTextItem(gameOverPromptText, textY + 68);
    scene->addItem(gameOverPromptText);
}

void Game::updateScoreText() {
    if (scoreText != nullptr) {
        scoreText->setPlainText(
            QStringLiteral("得分：%1").arg(scoreBoard->current()));
    }
}

void Game::updateReadyBestText() {
    if (readyBestText != nullptr) {
        readyBestText->setPlainText(
            QStringLiteral("最高分：%1").arg(scoreBoard->best()));
        centerTextItem(readyBestText, 170);
    }
}
