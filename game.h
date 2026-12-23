#ifndef GAME_H
#define GAME_H

#include <QElapsedTimer>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QHash>
#include <QList>
#include <QPixmap>
#include <QPointF>
#include <QTimer>

#include "bird.h"
#include "pipe.h"
#include "scoreboard.h"

class AudioManager;
class QGraphicsPixmapItem;
class QGraphicsRectItem;
class QGraphicsTextItem;
class QKeyEvent;
class QShowEvent;

class Game : public QGraphicsView {
    Q_OBJECT

public:
    enum class GameState {
        Ready,
        Running,
        GameOver
    };

    explicit Game(QWidget* parent = nullptr);
    ~Game() override;

    bool isInitialized() const;
    void keyPressEvent(QKeyEvent* event) override;
    void restartGame();

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void gameLoop();

private:
    bool loadResources();
    void startGame();
    void resetRound();
    void spawnPipe();
    void updatePipes();
    void updatePowerUpPickup();
    void activateShield();
    bool isShieldActive() const;
    void triggerShieldImpact();
    void updateShieldVisuals();
    void updateShieldSparks();
    void clearShieldEffects();
    bool checkCollision();
    void finishGame();

    void clearPipes();
    void clearGameOverUi();
    void showReadyUi();
    void showRunningUi();
    void showGameOverUi();
    void updateScoreText();
    void updateReadyBestText();

    struct ShieldSpark {
        QGraphicsRectItem* item;
        QPointF velocity;
        int ticksLeft;
    };

    QGraphicsScene* scene;
    QGraphicsTextItem* scoreText;
    QGraphicsTextItem* titleText;
    QGraphicsTextItem* readyBestText;
    QGraphicsTextItem* readyPromptText;
    QGraphicsRectItem* gameOverOverlay;
    QGraphicsPixmapItem* gameOverImage;
    QGraphicsTextItem* gameOverScoreText;
    QGraphicsTextItem* gameOverBestText;
    QGraphicsTextItem* gameOverPromptText;
    QGraphicsPixmapItem* shieldItem;
    QGraphicsPixmapItem* shieldRippleItem;
    QGraphicsRectItem* shieldImpactFlash;
    Bird* bird;
    QTimer* timer;
    QList<Pipe*> pipes;
    ScoreBoard* scoreBoard;
    AudioManager* audioManager;
    QHash<QString, QPixmap> images;
    QList<ShieldSpark> shieldSparks;
    QElapsedTimer shieldTimer;
    QElapsedTimer shieldImpactTimer;
    QPointF currentShakeOffset;

    GameState state;
    bool settled;
    bool initialized;
    QElapsedTimer inputLockTimer;
    int pipesSpawned;
    int nextPowerUpPipe;
};

#endif // GAME_H
