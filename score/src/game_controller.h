#ifndef WHACK_GAME_CONTROLLER_H
#define WHACK_GAME_CONTROLLER_H

#include "score_manager.h"
#include "timer_manager.h"

namespace WhackGame
{

const int GAME_DURATION_SECONDS = 30;

enum GameState
{
    GAME_READY = 0,
    GAME_RUNNING,
    GAME_PAUSED,
    GAME_OVER
};

enum ButtonId
{
    BUTTON_PRIMARY = 0,
    BUTTON_RESTART = 1
};

struct ButtonRect
{
    float x;
    float y;
    float width;
    float height;
};

typedef int (*ClockFunc)();
int glutClockMs();

class GameController
{
public:
    explicit GameController(ClockFunc clock = glutClockMs);

    bool start();
    bool pause();
    bool resume();
    bool restart();
    bool togglePause();
    bool primaryAction();

    void update();

    bool registerHit();

    GameState   getState() const;
    const char* getStateName() const;
    bool        isRunning() const;
    int         getScore() const;
    int         getBestScore() const;
    bool        isNewBest() const;
    int         getTimeLeftSeconds() const;
    int         getTimeLeftMs() const;
    int         getRoundNumber() const;

    const char* getPrimaryButtonLabel() const;
    const char* getRestartButtonLabel() const;
    static ButtonRect getButtonRect(ButtonId id);
    static bool       buttonContains(ButtonId id, float worldX, float worldY);

private:
    void beginRound();

    ClockFunc    clock_;
    GameState    state_;
    TimerManager timer_;
    ScoreManager score_;
    int          round_;
};

}

#endif
