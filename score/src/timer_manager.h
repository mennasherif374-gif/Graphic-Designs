/*
 * timer_manager.h
 * ---------------------------------------------------------------------------
 * Whack-a-Mole  |  Person 3 : Game countdown timer
 *
 * A plain countdown that works with TIME VALUES given by the caller (in
 * milliseconds).  It never registers a glutTimerFunc itself, so pausing and
 * resuming can never create a second timer.  The GameController passes the
 * current time (glutGet(GLUT_ELAPSED_TIME)) on every call.
 *
 * Pause logic: while paused, update() does nothing; when we resume we restart
 * counting from "now", so the time spent in pause is never subtracted.
 * ---------------------------------------------------------------------------
 */
#ifndef WHACK_TIMER_MANAGER_H
#define WHACK_TIMER_MANAGER_H

namespace WhackGame
{

class TimerManager
{
public:
    explicit TimerManager(int durationSeconds);

    void start(int nowMs);             // full time again, and start counting
    void pause(int nowMs);             // stop counting (keeps the remaining time)
    void resume(int nowMs);            // continue from the remaining time
    void update(int nowMs);            // call every frame while the game runs

    int  getRemainingMs() const;
    int  getRemainingSeconds() const;  // rounded UP: 30, 29 ... 1, 0
    bool isRunning() const;
    bool isFinished() const;           // remaining time reached 0

private:
    int  durationMs_;
    int  remainingMs_;
    int  lastTickMs_;                  // time of the last update
    bool running_;
};

} // namespace WhackGame

#endif // WHACK_TIMER_MANAGER_H
