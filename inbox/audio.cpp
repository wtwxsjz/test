#include "audio.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QUrl>

AudioManager::AudioManager(QObject *parent)
    : QObject(parent)
    , muted(false)
{
    loadEffect(flapSound, QStringLiteral("flap.wav"), 0.55);
    loadEffect(scoreSound, QStringLiteral("score.wav"), 0.65);
    loadEffect(hitSound, QStringLiteral("hit.wav"), 0.70);
    loadEffect(newRecordSound, QStringLiteral("new_record.wav"), 0.75);
}

void AudioManager::loadEffect(QSoundEffect &effect, const QString &fileName, qreal volume)
{
    const QString qrcPath = QStringLiteral(":/assets/audio/") + fileName;
    if (QFile::exists(qrcPath)) {
        effect.setSource(QUrl(QStringLiteral("qrc:/assets/audio/") + fileName));
    } else {
        // Graceful fallback to local assets/audio or parent repo ../assets/audio
        const QStringList candidates = {
            QDir::currentPath() + QStringLiteral("/assets/audio/") + fileName,
            QCoreApplication::applicationDirPath() + QStringLiteral("/assets/audio/") + fileName,
            QDir::currentPath() + QStringLiteral("/../assets/audio/") + fileName,
            QCoreApplication::applicationDirPath() + QStringLiteral("/../assets/audio/") + fileName
        };
        for (const QString &candidate : candidates) {
            if (QFile::exists(candidate)) {
                effect.setSource(QUrl::fromLocalFile(candidate));
                break;
            }
        }
    }
    effect.setLoopCount(1);
    effect.setVolume(volume);
}

void AudioManager::setMuted(bool value)
{
    muted = value;
}

bool AudioManager::isMuted() const
{
    return muted;
}

void AudioManager::playEffect(QSoundEffect &effect)
{
    if (muted || !effect.source().isValid()) {
        return;
    }
    if (effect.isPlaying()) {
        effect.stop();
    }
    effect.play();
}

void AudioManager::playFlap()
{
    playEffect(flapSound);
}

void AudioManager::playScore()
{
    playEffect(scoreSound);
}

void AudioManager::playHit()
{
    playEffect(hitSound);
}

void AudioManager::playNewRecord()
{
    playEffect(newRecordSound);
}
