#ifndef DIFFICULTY_H
#define DIFFICULTY_H

#include <QtGlobal>

class DifficultyController {
public:
    struct Profile {
        qreal speed;
        int gap;
    };

    static Profile profileForScore(int score);
};

#endif // DIFFICULTY_H
