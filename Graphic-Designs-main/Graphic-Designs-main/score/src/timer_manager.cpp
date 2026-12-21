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
    if (!running_) return;

    int elapsed = nowMs - lastTickMs_;
    if (elapsed < 0) elapsed = 0;
    lastTickMs_ = nowMs;

    remainingMs_ -= elapsed;
    if (remainingMs_ <= 0)
    {
        remainingMs_ = 0;
        running_ = false;
    }
}

void TimerManager::pause(int nowMs)
{
    if (!running_) return;
    update(nowMs);
    running_ = false;
}

void TimerManager::resume(int nowMs)
{
    if (running_ || remainingMs_ <= 0) return;
    lastTickMs_ = nowMs;
    running_ = true;
}

int  TimerManager::getRemainingMs() const      { return remainingMs_; }
int  TimerManager::getRemainingSeconds() const { return (remainingMs_ + 999) / 1000; }
bool TimerManager::isRunning() const           { return running_; }
bool TimerManager::isFinished() const          { return remainingMs_ <= 0; }

}
