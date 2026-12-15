/*
 * timer_manager.cpp  --  Person 3 : Game countdown timer
 */
#include "timer_manager.h"

namespace WhackGame
{

TimerManager::TimerManager(int durationSeconds)
    : durationMs_(durationSeconds * 1000),
      remainingMs_(durationSeconds * 1000),
      lastTickMs_(0),
      running_(false)
{
}

void TimerManager::start(int nowMs)
{
    remainingMs_ = durationMs_;
    lastTickMs_  = nowMs;
    running_     = true;
}

void TimerManager::update(int nowMs)
{
    if (!running_) return;                         // paused or finished: nothing to count

    int elapsed = nowMs - lastTickMs_;
    if (elapsed < 0) elapsed = 0;                  // protects against a clock that goes backwards
    lastTickMs_ = nowMs;

    remainingMs_ -= elapsed;
    if (remainingMs_ <= 0)                         // time is over
    {
        remainingMs_ = 0;
        running_ = false;
    }
}

void TimerManager::pause(int nowMs)
{
    if (!running_) return;
    update(nowMs);                                 // count the time up to this moment first
    running_ = false;
}

void TimerManager::resume(int nowMs)
{
    if (running_ || remainingMs_ <= 0) return;     // already running, or already finished
    lastTickMs_ = nowMs;                           // the pause time is NOT counted
    running_ = true;
}

int  TimerManager::getRemainingMs() const      { return remainingMs_; }
int  TimerManager::getRemainingSeconds() const { return (remainingMs_ + 999) / 1000; }
bool TimerManager::isRunning() const           { return running_; }
bool TimerManager::isFinished() const          { return remainingMs_ <= 0; }

} // namespace WhackGame
