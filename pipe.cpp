#include "pipe.h"

#include <QGraphicsScene>
#include <QRandomGenerator>

Pipe::Pipe(const QPixmap& pipeImage,
           qreal pipeSpeed,
           int pipeGap,
           bool withPowerUp,
           const QPixmap& powerUpImage)
	: isPassed(false),
	  shieldCollisionAbsorbed(false),
	  topPipe(nullptr),
	  bottomPipe(nullptr),
	  powerUp(nullptr),
	  speed(pipeSpeed),
	  gap(pipeGap),
	  topHeight(QRandomGenerator::global()->bounded(100, 250)),
	  bottomHeight(600 - topHeight - gap) {
	const QPixmap scaledPipe =
		pipeImage.scaled(QSize(50, 600), Qt::IgnoreAspectRatio);

	bottomPipe = new QGraphicsPixmapItem(
		scaledPipe.scaled(QSize(50, bottomHeight), Qt::IgnoreAspectRatio));

	QTransform transform;
	transform.translate(0, pipeImage.height());
	transform.scale(1, -1);
	const QPixmap mirroredPipe = pipeImage.transformed(transform);
	topPipe = new QGraphicsPixmapItem(
		mirroredPipe.scaled(QSize(50, topHeight), Qt::IgnoreAspectRatio));

	addToGroup(topPipe);
	addToGroup(bottomPipe);
	topPipe->setPos(0, 0);
	bottomPipe->setPos(0, topHeight + gap);

	if (withPowerUp && !powerUpImage.isNull()) {
		powerUp = new QGraphicsPixmapItem(powerUpImage);
		addToGroup(powerUp);
		powerUp->setPos(
			(50 - powerUp->pixmap().width()) / 2.0,
			topHeight + gap / 2.0 - powerUp->pixmap().height() / 2.0);
	}

	setPos(400, 0);
}

void Pipe::movePipe() {
	setX(x() - speed);
}

bool Pipe::isOffScreen() const {
	return x() < -60;
}

bool Pipe::hasPowerUp() const {
	return powerUp != nullptr;
}

QGraphicsPixmapItem* Pipe::powerUpItem() const {
	return powerUp;
}

void Pipe::consumePowerUp() {
	if (powerUp == nullptr) {
		return;
	}

	QGraphicsScene* ownerScene = powerUp->scene();
	removeFromGroup(powerUp);
	if (ownerScene != nullptr) {
		ownerScene->removeItem(powerUp);
	}
	delete powerUp;
	powerUp = nullptr;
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
