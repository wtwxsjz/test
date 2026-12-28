#include "bird.h"

#include <algorithm>
#include <cmath>

Bird::Bird(const QPixmap &upFrame, const QPixmap &midFrame, const QPixmap &downFrame)
    : velocityY(0.0)
    , horizontalDir(0)
    , flapAnimTimer(0)
{
    setTransformationMode(Qt::SmoothTransformation);
    setSkinFrames(upFrame, midFrame, downFrame);
    setZValue(15.0);
    reset();
}

void Bird::setSkinFrames(const QPixmap &upFrame, const QPixmap &midFrame, const QPixmap &downFrame)
{
    upFlapFrame = upFrame.scaled(kSpriteSize, kSpriteSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    midFlapFrame = midFrame.scaled(kSpriteSize, kSpriteSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    downFlapFrame = downFrame.scaled(kSpriteSize, kSpriteSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    setPixmap(midFlapFrame);
    setTransformOriginPoint(pixmap().width() * 0.5, pixmap().height() * 0.5);
}

void Bird::flap()
{
    velocityY = kLift;
    flapAnimTimer = 14;
    applyWingFrame();
}

void Bird::setHorizontalInput(int direction)
{
    horizontalDir = std::clamp(direction, -1, 1);
}

void Bird::updatePosition()
{
    velocityY += kGravity;
    velocityY = std::clamp<qreal>(velocityY, -12.0, 11.5);

    qreal nextX = x() + static_cast<qreal>(horizontalDir) * kHorizontalSpeed;
    nextX = std::clamp(nextX, kMinX, kMaxX);

    qreal nextY = y() + velocityY;
    if (nextY < -8.0) {
        nextY = -8.0;
        velocityY = 0.0;
    }

    setPos(nextX, nextY);

    if (flapAnimTimer > 0) {
        --flapAnimTimer;
    }
    applyWingFrame();

    // Gentle, expressive Ghibli pitch rotation
    const qreal targetAngle = std::clamp(velocityY * 3.1, -24.0, 42.0);
    setRotation(rotation() + (targetAngle - rotation()) * 0.28);
}

void Bird::updateIdleBob(int tick)
{
    const qreal bobY = kDefaultY + std::sin(tick * 0.085) * 9.0;
    setPos(kDefaultX, bobY);
    if (tick % 24 == 0) {
        flapAnimTimer = 10;
    } else if (flapAnimTimer > 0) {
        --flapAnimTimer;
    }
    applyWingFrame();
    setRotation(std::sin(tick * 0.085) * 4.5);
}

void Bird::setAutopilotPose(qreal targetY, qreal tiltDegrees, bool triggerFlap)
{
    const qreal nextY = y() + (targetY - y()) * 0.14;
    setPos(x(), nextY);
    if (triggerFlap) {
        flapAnimTimer = 12;
    } else if (flapAnimTimer > 0) {
        --flapAnimTimer;
    }
    applyWingFrame();
    setRotation(rotation() + (tiltDegrees - rotation()) * 0.22);
}

void Bird::releaseAutopilot(qreal exitVelocityY)
{
    velocityY = exitVelocityY;
}

void Bird::reset()
{
    velocityY = 0.0;
    horizontalDir = 0;
    flapAnimTimer = 0;
    setPos(kDefaultX, kDefaultY);
    setRotation(0.0);
    setPixmap(midFlapFrame);
}

bool Bird::isOutOfBounds(qreal sceneHeight) const
{
    const qreal centerY = y() + pixmap().height() * 0.5;
    return centerY >= sceneHeight - 10.0;
}

qreal Bird::verticalVelocity() const
{
    return velocityY;
}

QPainterPath Bird::shape() const
{
    // Forgiving inner ellipse hitbox matching the watercolor bird's body
    QPainterPath path;
    const QRectF bounds = boundingRect();
    const qreal cx = bounds.center().x();
    const qreal cy = bounds.center().y();
    path.addEllipse(QPointF(cx, cy + 1.0), bounds.width() * 0.27, bounds.height() * 0.24);
    return path;
}

void Bird::applyWingFrame()
{
    // True 3-frame wingbeat: downstroke -> upstroke -> smooth mid-glide
    if (flapAnimTimer > 8) {
        setPixmap(downFlapFrame);
    } else if (flapAnimTimer > 3) {
        setPixmap(upFlapFrame);
    } else {
        setPixmap(midFlapFrame);
    }
}
