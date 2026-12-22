#ifndef AUDIO_H
#define AUDIO_H

#include <QObject>
#include <QSoundEffect>

class QUrl;

class AudioManager : public QObject {
public:
    explicit AudioManager(QObject* parent = nullptr);

    void setMuted(bool muted);
    bool isMuted() const;

    void playFlap();
    void playScore();
    void playHit();
    void playNewRecord();

private:
    void configure(QSoundEffect& effect, const QUrl& source, qreal volume);
    void play(QSoundEffect& effect);

    QSoundEffect flapEffect;
    QSoundEffect scoreEffect;
    QSoundEffect hitEffect;
    QSoundEffect newRecordEffect;
    bool muted;
};

#endif // AUDIO_H
