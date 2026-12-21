#ifndef SCOREBOARD_H
#define SCOREBOARD_H

class ScoreBoard {
public:
    ScoreBoard();

    void reset();
    int addPoint();
    void loadBest();
    bool commitBest();

    int current() const;
    int best() const;

private:
    int currentScore;
    int bestScore;
};

#endif // SCOREBOARD_H
