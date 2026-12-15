/*
 * game_controller.h
 * ---------------------------------------------------------------------------
 * Whack-a-Mole  |  Person 3 : Game state, controls, score and timer together
 *
 * The GameController is the "brain" of one game session.  It owns the score,
 * the countdown and the game state, and it refuses invalid state changes
 * (for example: resume while the game is running).
 *
 * STATES                      ALLOWED CHANGES
 *   GAME_READY    (waiting)      start()      -> GAME_RUNNING
 *   GAME_RUNNING                 pause()      -> GAME_PAUSED
 *                                time is over -> GAME_OVER   (done in update())
 *   GAME_PAUSED                  resume()     -> GAME_RUNNING
 *   GAME_OVER                    -
 *   any state                    restart()    -> GAME_RUNNING with a fresh round
 *
 * Person 4 (integration) must call update() once per frame/tick.
 * Person 2 (mole movement) should move moles only while isRunning() is true,
 * and start from scratch whenever getRoundNumber() changes.
 * ---------------------------------------------------------------------------
 */
#ifndef WHACK_GAME_CONTROLLER_H
#define WHACK_GAME_CONTROLLER_H

#include "score_manager.h"
#include "timer_manager.h"

namespace WhackGame
{

const int GAME_DURATION_SECONDS = 30;          // length of one round

enum GameState
{
    GAME_READY = 0,    // before the first start
    GAME_RUNNING,
    GAME_PAUSED,
    GAME_OVER          // time is over
};

// The two buttons of the game.  Only their LOGIC and POSITION are defined here;
// drawing them and writing their text belongs to the graphics / text members.
enum ButtonId
{
    BUTTON_PRIMARY = 0,    // Start / Pause / Resume / Play Again (depends on the state)
    BUTTON_RESTART = 1
};

// A rectangle in WORLD coordinates (same system as graphics.h, 800 x 600, origin bottom-left).
struct ButtonRect
{
    float x;
    float y;
    float width;
    float height;
};

// The game reads the current time through this function (in milliseconds).
// The default one is glutGet(GLUT_ELAPSED_TIME); tests can pass a fake clock.
typedef int (*ClockFunc)();
int glutClockMs();

class GameController
{
public:
    explicit GameController(ClockFunc clock = glutClockMs);

    // ---- game controls (each returns true if the change was allowed) ----
    bool start();             // GAME_READY   -> GAME_RUNNING
    bool pause();             // GAME_RUNNING -> GAME_PAUSED
    bool resume();            // GAME_PAUSED  -> GAME_RUNNING
    bool restart();           // any state    -> new round, GAME_RUNNING
    bool togglePause();       // pause or resume, whichever is possible
    bool primaryAction();     // what the main button does in the current state

    // ---- called every frame by the integration code ----
    void update();            // advances the timer; moves to GAME_OVER when time is over

    // ---- called by the input handler when a mole was really hit ----
    bool registerHit();       // +score, only while the game is running

    // ---- getters for the graphics / text members ----
    GameState   getState() const;
    const char* getStateName() const;          // "READY", "RUNNING", "PAUSED", "GAME OVER"
    bool        isRunning() const;             // true only in GAME_RUNNING
    int         getScore() const;
    int         getBestScore() const;
    bool        isNewBest() const;             // this round beat the old best score
    int         getTimeLeftSeconds() const;    // 30 ... 0
    int         getTimeLeftMs() const;
    int         getRoundNumber() const;        // 0 before the first start, +1 on every new round

    // ---- buttons ----
    const char* getPrimaryButtonLabel() const; // "Start", "Pause", "Resume" or "Play Again"
    const char* getRestartButtonLabel() const; // "Restart"
    static ButtonRect getButtonRect(ButtonId id);
    static bool       buttonContains(ButtonId id, float worldX, float worldY);

private:
    void beginRound();                         // shared by start() and restart()

    ClockFunc    clock_;
    GameState    state_;
    TimerManager timer_;
    ScoreManager score_;
    int          round_;
};

} // namespace WhackGame

#endif // WHACK_GAME_CONTROLLER_H
