/*
 * game_controller.cpp  --  Person 3 : Game state, controls, score and timer
 */
#include "game_controller.h"

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

namespace WhackGame
{

namespace
{
// Button layout in world coordinates: a free strip above the lawn (y > 480).
const float BUTTON_Y      = 486.0f;
const float BUTTON_WIDTH  = 120.0f;
const float BUTTON_HEIGHT = 32.0f;
const float BUTTON_X_PRIMARY = 20.0f;
const float BUTTON_X_RESTART = 150.0f;
}

// Default clock: milliseconds since glutInit().
int glutClockMs()
{
    return glutGet(GLUT_ELAPSED_TIME);
}

GameController::GameController(ClockFunc clock)
    : clock_(clock),
      state_(GAME_READY),
      timer_(GAME_DURATION_SECONDS),
      score_(),
      round_(0)
{
}

// ------------------------------- game controls -----------------------------

void GameController::beginRound()
{
    score_.startRound();
    timer_.start(clock_());
    state_ = GAME_RUNNING;
    ++round_;
}

bool GameController::start()
{
    if (state_ != GAME_READY) return false;        // starting twice is not allowed
    beginRound();
    return true;
}

bool GameController::pause()
{
    update();                                      // maybe the time just ran out
    if (state_ != GAME_RUNNING) return false;
    timer_.pause(clock_());
    state_ = GAME_PAUSED;
    return true;
}

bool GameController::resume()
{
    if (state_ != GAME_PAUSED) return false;
    timer_.resume(clock_());
    state_ = GAME_RUNNING;
    return true;
}

bool GameController::restart()
{
    beginRound();                                  // allowed from every state
    return true;
}

bool GameController::togglePause()
{
    if (state_ == GAME_RUNNING) return pause();
    if (state_ == GAME_PAUSED)  return resume();
    return false;
}

bool GameController::primaryAction()
{
    switch (state_)
    {
    case GAME_READY:   return start();
    case GAME_RUNNING: return pause();
    case GAME_PAUSED:  return resume();
    default:           return restart();           // GAME_OVER -> "Play Again"
    }
}

// --------------------------------- per frame -------------------------------

void GameController::update()
{
    if (state_ != GAME_RUNNING) return;            // no time passes while not running

    timer_.update(clock_());
    if (timer_.isFinished())
        state_ = GAME_OVER;
}

bool GameController::registerHit()
{
    update();                                      // a click after the end of time must not count
    if (state_ != GAME_RUNNING) return false;
    score_.addHit();
    return true;
}

// ---------------------------------- getters --------------------------------

GameState GameController::getState() const          { return state_; }
bool      GameController::isRunning() const         { return state_ == GAME_RUNNING; }
int       GameController::getScore() const          { return score_.getScore(); }
int       GameController::getBestScore() const      { return score_.getBestScore(); }
bool      GameController::isNewBest() const         { return score_.isNewBest(); }
int       GameController::getTimeLeftSeconds() const { return timer_.getRemainingSeconds(); }
int       GameController::getTimeLeftMs() const     { return timer_.getRemainingMs(); }
int       GameController::getRoundNumber() const    { return round_; }

const char* GameController::getStateName() const
{
    switch (state_)
    {
    case GAME_READY:   return "READY";
    case GAME_RUNNING: return "RUNNING";
    case GAME_PAUSED:  return "PAUSED";
    default:           return "GAME OVER";
    }
}

// ---------------------------------- buttons --------------------------------

const char* GameController::getPrimaryButtonLabel() const
{
    switch (state_)
    {
    case GAME_READY:   return "Start";
    case GAME_RUNNING: return "Pause";
    case GAME_PAUSED:  return "Resume";
    default:           return "Play Again";
    }
}

const char* GameController::getRestartButtonLabel() const
{
    return "Restart";
}

ButtonRect GameController::getButtonRect(ButtonId id)
{
    ButtonRect r;
    r.x      = (id == BUTTON_PRIMARY) ? BUTTON_X_PRIMARY : BUTTON_X_RESTART;
    r.y      = BUTTON_Y;
    r.width  = BUTTON_WIDTH;
    r.height = BUTTON_HEIGHT;
    return r;
}

bool GameController::buttonContains(ButtonId id, float worldX, float worldY)
{
    const ButtonRect r = getButtonRect(id);
    return worldX >= r.x && worldX <= r.x + r.width &&
           worldY >= r.y && worldY <= r.y + r.height;
}

} // namespace WhackGame
