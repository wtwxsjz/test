#include "pipe.h"

#include <QRandomGenerator>

Pipe::Pipe(const QPixmap& pipeImage, qreal pipeSpeed, int pipeGap)
	: isPassed(false),
	  topPipe(nullptr),
	  bottomPipe(nullptr),
	  speed(pipeSpeed),
	  gap(pipeGap),
	  topHeight(QRandomGenerator::global()->bounded(100, 250)),
	  bottomHeight(600 - topHeight - gap) {
	const QPixmap scaledPipe =
		pipeImage.scaled(QSize(50, 600), Qt::IgnoreAspectRatio);

	bottomPipe = new QGraphicsPixmapItem(
		scaledPipe.scaled(QSize(50, bottomHeight), Qt::IgnoreAspectRatio));

	QTransform transform;
	transform.translate(pipeImage.width() / 2.0, pipeImage.height() / 2.0);
	transform.rotate(180);
	transform.translate(-pipeImage.width() / 2.0, -pipeImage.height() / 2.0);
	const QPixmap rotatedPipe = pipeImage.transformed(transform);
	topPipe = new QGraphicsPixmapItem(
		rotatedPipe.scaled(QSize(50, topHeight), Qt::IgnoreAspectRatio));

	addToGroup(topPipe);
	addToGroup(bottomPipe);
	topPipe->setPos(0, 0);
	bottomPipe->setPos(0, topHeight + gap);
	setPos(400, 0);
}

void Pipe::movePipe() {
	setX(x() - speed);
}

bool Pipe::isOffScreen() const {
	return x() < -60;
}

QRectF Pipe::boundingRect() const {
	QRectF topRect = topPipe->boundingRect().translated(topPipe->pos());
	QRectF bottomRect = bottomPipe->boundingRect().translated(bottomPipe->pos());
	return topRect.united(bottomRect);
}

QPainterPath Pipe::shape() const {
	QPainterPath path;
	path.addRect(topPipe->boundingRect().translated(topPipe->pos()));
	path.addRect(bottomPipe->boundingRect().translated(bottomPipe->pos()));
	return path;
}
