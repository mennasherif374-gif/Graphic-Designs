/*
 * score_manager.h
 * ---------------------------------------------------------------------------
 * Whack-a-Mole  |  Person 3 : Score System + Best Score
 *
 * Keeps the score of the current round and the best score of the program run.
 * It does NOT know about the game state (running / paused ...): the
 * GameController only calls addHit() when a hit is valid.
 * ---------------------------------------------------------------------------
 */
#ifndef WHACK_SCORE_MANAGER_H
#define WHACK_SCORE_MANAGER_H

namespace WhackGame
{

const int POINTS_PER_HIT = 1;          // points for one whacked mole

class ScoreManager
{
public:
    ScoreManager();

    void startRound();                 // score = 0  (the best score is kept)
    void addHit();                     // score += POINTS_PER_HIT, updates the best score

    int  getScore() const;
    int  getBestScore() const;
    bool isNewBest() const;            // true if this round beat the best of the earlier rounds

private:
    int score_;
    int bestScore_;
    int bestBeforeRound_;              // best score when the current round started
};

} // namespace WhackGame

#endif // WHACK_SCORE_MANAGER_H
