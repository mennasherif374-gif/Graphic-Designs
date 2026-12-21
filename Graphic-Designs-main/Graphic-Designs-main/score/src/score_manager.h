#ifndef WHACK_SCORE_MANAGER_H
#define WHACK_SCORE_MANAGER_H

namespace WhackGame
{

const int POINTS_PER_HIT = 1;

class ScoreManager
{
public:
    ScoreManager();

    void startRound();
    void addHit();

    int  getScore() const;
    int  getBestScore() const;
    bool isNewBest() const;

private:
    int score_;
    int bestScore_;
    int bestBeforeRound_;
};

}

#endif
