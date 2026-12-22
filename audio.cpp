#include "audio.h"

#include <QUrl>

AudioManager::AudioManager(QObject* parent)
    : QObject(parent), muted(false) {
    configure(flapEffect,
              QUrl(QStringLiteral("qrc:/assets/audio/flap.wav")),
              0.55);
    configure(scoreEffect,
              QUrl(QStringLiteral("qrc:/assets/audio/score.wav")),
              0.65);
    configure(hitEffect,
              QUrl(QStringLiteral("qrc:/assets/audio/hit.wav")),
              0.70);
    configure(newRecordEffect,
              QUrl(QStringLiteral("qrc:/assets/audio/new_record.wav")),
              0.67);
}

void AudioManager::setMuted(bool muted) {
    this->muted = muted;
}

bool AudioManager::isMuted() const {
    return muted;
}

void AudioManager::playFlap() {
    play(flapEffect);
}

void AudioManager::playScore() {
    play(scoreEffect);
}

void AudioManager::playHit() {
    play(hitEffect);
}

void AudioManager::playNewRecord() {
    play(newRecordEffect);
}

void AudioManager::configure(QSoundEffect& effect,
                             const QUrl& source,
                             qreal volume) {
    effect.setSource(source);
    effect.setVolume(volume);
    effect.setLoopCount(1);
}

void AudioManager::play(QSoundEffect& effect) {
    if (!muted && effect.status() != QSoundEffect::Error) {
        effect.play();
    }
}
