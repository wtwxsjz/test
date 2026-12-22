#ifndef PIPE_H
#define PIPE_H

#include <QGraphicsItemGroup>
#include <QGraphicsPixmapItem>
#include <QPixmap>

class Pipe : public QGraphicsItemGroup {
public:
	Pipe(const QPixmap& pipeImage, qreal pipeSpeed, int pipeGap);
	void movePipe();
	bool isOffScreen() const;
	QRectF boundingRect() const override;  // 自定义边界矩形
	QPainterPath shape() const override;   // 自定义形状，便于碰撞检测

public:
	bool isPassed;
private:
	QGraphicsPixmapItem* topPipe;
	QGraphicsPixmapItem* bottomPipe;
	qreal speed;
	int gap;
	int topHeight;
	int bottomHeight;
};

#endif // PIPE_H
