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
#include <QShowEvent>
#include <QStringList>

namespace {
constexpr int kSceneWidth = 400;
constexpr int kSceneHeight = 600;
constexpr int kFrameMs = 20;
constexpr int kGameOverInputLockMs = 300;
constexpr int kGameOverOverlayAlpha = 110;
constexpr int kPipeWidth = 50;
constexpr int kScoreX = 10;
constexpr int kScoreY = 10;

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
      bird(nullptr),
      timer(nullptr),
      scoreBoard(nullptr),
      audioManager(nullptr),
      state(GameState::Ready),
      settled(false),
      initialized(false) {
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
    scene->addItem(bird);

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
        QString::fromLatin1(kGameOverResource)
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

    scoreBoard->reset();
    bird->reset();
    settled = false;

    spawnPipe();
    state = GameState::Running;

    updateScoreText();
    showRunningUi();
    timer->start(kFrameMs);
}

void Game::spawnPipe() {
    const DifficultyController::Profile profile =
        DifficultyController::profileForScore(scoreBoard->current());
    Pipe* pipe =
        new Pipe(images.value(QString::fromLatin1(kPipeResource)),
                 profile.speed,
                 profile.gap);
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

bool Game::checkCollision() {
    if (settled) {
        return false;
    }

    if (bird->isOutOfBounds()) {
        settled = true;
        return true;
    }

    for (Pipe* pipe : pipes) {
        if (bird->collidesWithItem(pipe)) {
            settled = true;
            return true;
        }
    }

    return false;
}

void Game::finishGame() {
    if (state != GameState::Running || !settled) {
        return;
    }

    timer->stop();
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
