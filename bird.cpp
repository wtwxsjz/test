#include "bird.h"

#include <QSize>

Bird::Bird(const QPixmap& midFlap,
           const QPixmap& upFlap,
           const QPixmap& downFlap)
    : midFlapFrame(midFlap.scaled(QSize(40, 40), Qt::IgnoreAspectRatio)),
      upFlapFrame(upFlap.scaled(QSize(40, 40), Qt::IgnoreAspectRatio)),
      downFlapFrame(downFlap.scaled(QSize(40, 40), Qt::IgnoreAspectRatio)),
      velocity(0),
      gravity(0.98),
      lift(-10) {
    reset();
}

void Bird::flap() {
    velocity = lift;
    setPixmap(upFlapFrame);
}

void Bird::updatePosition() {
    velocity += gravity;
    setY(y() + velocity);
    setPixmap(downFlapFrame);
}

void Bird::reset() {
    setPos(100, 300);
    velocity = 0;
    setPixmap(midFlapFrame);
}

bool Bird::isOutOfBounds() const {
    return y() <= 0 || y() + boundingRect().height() >= 600;
}
