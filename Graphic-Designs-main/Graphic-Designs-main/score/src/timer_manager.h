#ifndef WHACK_TIMER_MANAGER_H
#define WHACK_TIMER_MANAGER_H

namespace WhackGame
{

class TimerManager
{
public:
    explicit TimerManager(int durationSeconds);

    void start(int nowMs);
    void pause(int nowMs);
    void resume(int nowMs);
    void update(int nowMs);

    int  getRemainingMs() const;
    int  getRemainingSeconds() const;
    bool isRunning() const;
    bool isFinished() const;

private:
    int  durationMs_;
    int  remainingMs_;
    int  lastTickMs_;
    bool running_;
};

}

#endif
