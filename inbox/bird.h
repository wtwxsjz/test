#ifndef BIRD_H
#define BIRD_H

#include <QGraphicsPixmapItem>
#include <QPainterPath>
#include <QPixmap>

class Bird : public QGraphicsPixmapItem
{
public:
    static constexpr qreal kGravity = 0.84;
    static constexpr qreal kLift = -9.4;
    static constexpr qreal kMinX = 95.0;
    static constexpr qreal kMaxX = 365.0;
    static constexpr qreal kDefaultX = 215.0;
    static constexpr qreal kDefaultY = 248.0;
    static constexpr qreal kHorizontalSpeed = 4.6;
    static constexpr int kSpriteSize = 72;

    Bird(const QPixmap &upFrame, const QPixmap &midFrame, const QPixmap &downFrame);

    void setSkinFrames(const QPixmap &upFrame, const QPixmap &midFrame, const QPixmap &downFrame);
    void flap();
    void setHorizontalInput(int direction); // -1 left, 0 none, +1 right
    void updatePosition();
    void updateIdleBob(int tick);
    void setAutopilotPose(qreal targetY, qreal tiltDegrees, bool triggerFlap);
    void releaseAutopilot(qreal exitVelocityY = -2.2);
    void reset();

    bool isOutOfBounds(qreal sceneHeight) const;
    qreal verticalVelocity() const;
    QPainterPath shape() const override;

private:
    void applyWingFrame();

    QPixmap upFlapFrame;
    QPixmap midFlapFrame;
    QPixmap downFlapFrame;

    qreal velocityY;
    int horizontalDir;
    int flapAnimTimer;
};

#endif // BIRD_H
