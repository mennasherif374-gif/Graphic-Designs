/*
 * score_manager.cpp  --  Person 3 : Score System + Best Score
 */
#include "score_manager.h"

namespace WhackGame
{

ScoreManager::ScoreManager()
    : score_(0), bestScore_(0), bestBeforeRound_(0)
{
}

void ScoreManager::startRound()
{
    score_ = 0;
    bestBeforeRound_ = bestScore_;     // remember the record we have to beat
}

void ScoreManager::addHit()
{
    score_ += POINTS_PER_HIT;
    if (score_ > bestScore_)           // the best score never goes down
        bestScore_ = score_;
}

int ScoreManager::getScore() const     { return score_; }
int ScoreManager::getBestScore() const { return bestScore_; }

bool ScoreManager::isNewBest() const
{
    return bestScore_ > bestBeforeRound_;
}

} // namespace WhackGame
