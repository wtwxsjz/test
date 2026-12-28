#ifndef AUDIO_H
#define AUDIO_H

#include <QObject>
#include <QSoundEffect>

class AudioManager : public QObject
{
    Q_OBJECT

public:
    explicit AudioManager(QObject *parent = nullptr);

    void setMuted(bool muted);
    bool isMuted() const;

    void playFlap();
    void playScore();
    void playHit();
    void playNewRecord();

private:
    void loadEffect(QSoundEffect &effect, const QString &fileName, qreal volume);
    void playEffect(QSoundEffect &effect);

    QSoundEffect flapSound;
    QSoundEffect scoreSound;
    QSoundEffect hitSound;
    QSoundEffect newRecordSound;
    bool muted;
};

#endif // AUDIO_H
