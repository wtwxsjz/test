#include "pipe.h"

#include <QRandomGenerator>
#include <algorithm>
#include <cmath>

Pipe::Pipe(qreal startX,
           int gapTop,
           int gapHeight,
           qreal sceneHeight,
           const QPixmap &treeSprite,
           const QPixmap &cloudLarge,
           const QPixmap &cloudMedium,
           bool withPowerUp,
           const QPixmap &starSprite)
    : isPassed(false)
    , shieldCollisionAbsorbed(false)
    , treeItem(nullptr)
    , powerUp(nullptr)
    , swayPhase(QRandomGenerator::global()->generateDouble() * 6.28318)
    , treeBaseRotation(0.0)
{
    setPos(startX, 0.0);
    setZValue(5.0);

    // 1. Top Obstacles: Natural HORIZONTAL clouds with size & height variation (never vertical pillars)
    const double roll = QRandomGenerator::global()->generateDouble();
    auto addCloud = [&](const QPixmap &src, qreal dx, qreal centerY, qreal targetW, qreal phase) {
        const qreal aspect = (src.width() > 0) ? (static_cast<qreal>(src.height()) / src.width()) : 0.55;
        const int w = static_cast<int>(std::round(targetW));
        const int h = static_cast<int>(std::round(targetW * aspect));
        QPixmap scaled = src.scaled(w, h, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        auto *node = new QGraphicsPixmapItem(scaled);
        node->setTransformationMode(Qt::SmoothTransformation);
        const qreal baseY = centerY - h * 0.5;
        node->setPos(dx - w * 0.5, baseY);
        addToGroup(node);
        cloudNodes.push_back({ node, baseY, phase });
    };

    if (roll < 0.38) {
        // Large lush billowing horizontal cloud sitting right above the corridor
        const qreal cw = 215.0 + QRandomGenerator::global()->generateDouble() * 35.0;
        const qreal ch = cw * 0.56;
        addCloud(cloudLarge, 0.0, gapTop - ch * 0.44, cw, 0.0);
    } else if (roll < 0.72) {
        // Medium sleek horizontal cloud slightly higher + airy feel
        const qreal cw = 175.0 + QRandomGenerator::global()->generateDouble() * 30.0;
        const qreal ch = cw * 0.54;
        addCloud(cloudMedium, 0.0, gapTop - ch * 0.45, cw, 0.0);
    } else {
        // Staggered double-cloud cluster (lower medium + higher smaller cloud)
        const qreal cw1 = 165.0;
        const qreal ch1 = cw1 * 0.54;
        addCloud(cloudLarge, -16.0, gapTop - ch1 * 0.46, cw1, 0.0);

        const qreal cw2 = 128.0;
        const qreal ch2 = cw2 * 0.55;
        const qreal highY = std::max<qreal>(46.0, gapTop - ch1 - 12.0);
        addCloud(cloudMedium, 54.0, highY, cw2, 1.4);
    }

    // 2. Bottom Obstacle: Seasonal Watercolor Tree
    const qreal treeTop = static_cast<qreal>(gapTop + gapHeight);
    const qreal treeScale = 0.96 + QRandomGenerator::global()->generateDouble() * 0.08;
    const qreal targetH = std::max<qreal>(sceneHeight - treeTop + 26.0, 200.0) * treeScale;
    const qreal treeAspect = (treeSprite.height() > 0)
                                 ? (static_cast<qreal>(treeSprite.width()) / treeSprite.height())
                                 : 0.75;
    const int tH = static_cast<int>(std::round(targetH));
    const int tW = static_cast<int>(std::round(targetH * treeAspect));

    QPixmap scaledTree = treeSprite.scaled(tW, tH, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    treeItem = new QGraphicsPixmapItem(scaledTree);
    treeItem->setTransformationMode(Qt::SmoothTransformation);
    treeItem->setPos(-tW * 0.5, sceneHeight + 10.0 - tH);
    treeItem->setTransformOriginPoint(tW * 0.5, tH);
    addToGroup(treeItem);

    // 3. Optional Centered Invincibility Star (季风护佑)
    if (withPowerUp && !starSprite.isNull()) {
        powerUp = new QGraphicsPixmapItem(starSprite);
        powerUp->setTransformationMode(Qt::SmoothTransformation);
        const qreal starCenterY = gapTop + gapHeight * 0.5;
        powerUp->setPos(-starSprite.width() * 0.5, starCenterY - starSprite.height() * 0.5);
        powerUp->setZValue(6.0);
        addToGroup(powerUp);
    }
}

void Pipe::movePipe(qreal speed, int tick)
{
    setX(x() - speed);

    // Gentle cloud bobbing
    for (const CloudNode &node : cloudNodes) {
        const qreal bob = std::sin(tick * 0.032 + swayPhase + node.phaseOffset) * 3.5;
        node.item->setY(node.baseY + bob);
    }

    // Subtle breeze sway on the seasonal tree
    if (treeItem) {
        const qreal swayDeg = std::sin(tick * 0.028 + swayPhase) * 0.75;
        treeItem->setRotation(treeBaseRotation + swayDeg);
    }

    // Gentle pulse on the star
    if (powerUp) {
        const qreal pulse = 1.0 + std::sin(tick * 0.10 + swayPhase) * 0.08;
        powerUp->setTransformOriginPoint(powerUp->boundingRect().center());
        powerUp->setScale(pulse);
    }
}

bool Pipe::isOffScreen() const
{
    return x() < -260.0;
}

qreal Pipe::centerX() const
{
    return x();
}

bool Pipe::hasPowerUp() const
{
    return powerUp != nullptr;
}

QGraphicsPixmapItem *Pipe::powerUpItem() const
{
    return powerUp;
}

void Pipe::consumePowerUp()
{
    if (!powerUp) {
        return;
    }
    removeFromGroup(powerUp);
    delete powerUp;
    powerUp = nullptr;
}

QRectF Pipe::boundingRect() const
{
    return childrenBoundingRect();
}

QPainterPath Pipe::shape() const
{
    QPainterPath path;

    // Tight inner ellipse hitboxes for each horizontal cloud
    for (const CloudNode &node : cloudNodes) {
        const QRectF r = node.item->mapRectToParent(node.item->boundingRect());
        path.addEllipse(r.center(), r.width() * 0.31, r.height() * 0.27);
    }

    // Canopy + trunk forgiving hitbox for the seasonal tree
    if (treeItem) {
        const QRectF r = treeItem->mapRectToParent(treeItem->boundingRect());
        // Upper canopy ellipse
        path.addEllipse(QPointF(r.center().x(), r.top() + r.height() * 0.34),
                        r.width() * 0.31,
                        r.height() * 0.29);
        // Trunk rectangle
        const qreal trunkW = r.width() * 0.20;
        path.addRect(QRectF(r.center().x() - trunkW * 0.5,
                            r.top() + r.height() * 0.52,
                            trunkW,
                            r.height() * 0.48));
    }

    return path;
}
