#ifndef PIPE_H
#define PIPE_H

#include <QGraphicsItemGroup>
#include <QGraphicsPixmapItem>
#include <QPixmap>

class Pipe : public QGraphicsItemGroup {
public:
	Pipe(const QPixmap& pipeImage,
	     qreal pipeSpeed,
	     int pipeGap,
	     bool withPowerUp,
	     const QPixmap& powerUpImage);
	void movePipe();
	bool isOffScreen() const;
	bool hasPowerUp() const;
	QGraphicsPixmapItem* powerUpItem() const;
	void consumePowerUp();
	QRectF boundingRect() const override;  // 自定义边界矩形
	QPainterPath shape() const override;   // 自定义形状，便于碰撞检测

public:
	bool isPassed;
	bool shieldCollisionAbsorbed;
private:
	QGraphicsPixmapItem* topPipe;
	QGraphicsPixmapItem* bottomPipe;
	QGraphicsPixmapItem* powerUp;
	qreal speed;
	int gap;
	int topHeight;
	int bottomHeight;
};

#endif // PIPE_H
