#ifndef PIPE_H
#define PIPE_H

#include <QGraphicsItemGroup>
#include <QGraphicsPixmapItem>
#include <QPainterPath>
#include <QPixmap>
#include <QVector>

class Pipe : public QGraphicsItemGroup
{
public:
    Pipe(qreal startX,
         int gapTop,
         int gapHeight,
         qreal sceneHeight,
         const QPixmap &treeSprite,
         const QPixmap &cloudLarge,
         const QPixmap &cloudMedium,
         bool withPowerUp,
         const QPixmap &starSprite);

    void movePipe(qreal speed, int tick);
    bool isOffScreen() const;
    qreal centerX() const;

    bool hasPowerUp() const;
    QGraphicsPixmapItem *powerUpItem() const;
    void consumePowerUp();

    QRectF boundingRect() const override;
    QPainterPath shape() const override;

    bool isPassed;
    bool shieldCollisionAbsorbed;

private:
    struct CloudNode {
        QGraphicsPixmapItem *item;
        qreal baseY;
        qreal phaseOffset;
    };

    QVector<CloudNode> cloudNodes;
    QGraphicsPixmapItem *treeItem;
    QGraphicsPixmapItem *powerUp;
    qreal swayPhase;
    qreal treeBaseRotation;
};

#endif // PIPE_H
