#include "bird.h"

#include <QSize>

namespace {
constexpr int kAnimationStepTicks = 4;
}

Bird::Bird(const QPixmap& midFlap,
           const QPixmap& upFlap,
           const QPixmap& downFlap)
    : midFlapFrame(midFlap.scaled(QSize(40, 40), Qt::IgnoreAspectRatio)),
      upFlapFrame(upFlap.scaled(QSize(40, 40), Qt::IgnoreAspectRatio)),
      downFlapFrame(downFlap.scaled(QSize(40, 40), Qt::IgnoreAspectRatio)),
      velocity(0),
      gravity(0.98),
      lift(-10),
      animationPhase(0),
      animationTicks(0) {
    reset();
}

void Bird::flap() {
    velocity = lift;
    animationPhase = 1;
    animationTicks = 0;
    setPixmap(upFlapFrame);
}

void Bird::updatePosition() {
    velocity += gravity;
    setY(y() + velocity);
    advanceFlapAnimation();
}

void Bird::reset() {
    setPos(100, 300);
    velocity = 0;
    animationPhase = 0;
    animationTicks = 0;
    setPixmap(midFlapFrame);
}

void Bird::advanceFlapAnimation() {
    ++animationTicks;
    if (animationTicks < kAnimationStepTicks) {
        return;
    }

    animationTicks = 0;
    animationPhase = (animationPhase + 1) % 4;

    switch (animationPhase) {
    case 0:
    case 2:
        setPixmap(midFlapFrame);
        break;
    case 1:
        setPixmap(upFlapFrame);
        break;
    case 3:
        setPixmap(downFlapFrame);
        break;
    }
}

bool Bird::isOutOfBounds() const {
    return y() <= 0 || y() + boundingRect().height() >= 600;
}
