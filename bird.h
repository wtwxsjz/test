#ifndef BIRD_H
#define BIRD_H

#include <QGraphicsPixmapItem>
#include <QPixmap>

class Bird : public QGraphicsPixmapItem {
public:
    Bird(const QPixmap& midFlap,
         const QPixmap& upFlap,
         const QPixmap& downFlap);

    void flap();
    void updatePosition();
    void reset();
    bool isOutOfBounds() const;

private:
    void advanceFlapAnimation();

    QPixmap midFlapFrame;
    QPixmap upFlapFrame;
    QPixmap downFlapFrame;
    qreal velocity;
    qreal gravity;
    qreal lift;
    int animationPhase;
    int animationTicks;
};

#endif // BIRD_H
