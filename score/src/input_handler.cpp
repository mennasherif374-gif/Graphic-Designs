/*
 * input_handler.cpp  --  Person 3 : Mouse and keyboard handling
 */
#include "input_handler.h"

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cstdio>
#include <cstdlib>

namespace WhackGame
{

namespace
{
// GLUT callbacks are plain functions, so the handler keeps pointers to the game
// and to the hooks.  They are private to this file.
GameController* theGame = 0;
InputHooks      theHooks = { 0, 0, 0 };

const unsigned char KEY_ESCAPE = 27;
const unsigned char KEY_ENTER  = 13;
}

void bindInput(GameController* game, const InputHooks& hooks)
{
    theGame  = game;
    theHooks = hooks;
}

// ---------------------------------- mouse ----------------------------------
int handleMouseClick(int button, int state, int x, int y)
{
    if (theGame == 0 || theHooks.mouseToWorld == 0) return -1;
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return -1;   // only the press of the left button

    // GLUT gives pixels with the origin at the TOP-left; the hook converts them to world coordinates.
    float worldX, worldY;
    if (!theHooks.mouseToWorld(x, y, worldX, worldY))
        return -1;                                                      // click outside the game area

    // 1) Buttons
    if (GameController::buttonContains(BUTTON_PRIMARY, worldX, worldY))
    {
        theGame->primaryAction();
        return -1;
    }
    if (GameController::buttonContains(BUTTON_RESTART, worldX, worldY))
    {
        theGame->restart();
        return -1;
    }

    // 2) Moles (only while the game is running)
    theGame->update();                                                  // the time may have just ended
    if (!theGame->isRunning() || theHooks.findMoleAt == 0) return -1;

    const int hole = theHooks.findMoleAt(worldX, worldY);
    if (hole < 0) return -1;                                            // missed: no points, no penalty

    if (!theGame->registerHit()) return -1;
    if (theHooks.onMoleHit != 0) theHooks.onMoleHit(hole);              // the mole reacts (face, sinking)
    return hole;
}

void onMouse(int button, int state, int x, int y)
{
    handleMouseClick(button, state, x, y);
}

// --------------------------------- keyboard --------------------------------
bool handleKey(unsigned char key)
{
    if (theGame == 0) return false;

    switch (key)
    {
    case KEY_ESCAPE:
        std::exit(0);                                       // exit the program
        return true;

    case 's': case 'S': case KEY_ENTER:
        // S / Enter only starts a game (or starts a new one after GAME OVER)
        if (theGame->getState() == GAME_READY || theGame->getState() == GAME_OVER)
            theGame->primaryAction();
        return true;

    case 'p': case 'P':
        theGame->togglePause();
        return true;

    case 'r': case 'R':
        theGame->restart();
        return true;

    default:
        return false;
    }
}

void onKeyboard(unsigned char key, int, int)
{
    handleKey(key);
}

bool handleSpecialKey(int key)
{
    if (theGame == 0) return false;

    switch (key)
    {
    case GLUT_KEY_F1:
        theGame->primaryAction();                           // start / pause / resume / play again
        return true;

    case GLUT_KEY_F5:
        theGame->restart();
        return true;

    default:
        return false;
    }
}

void onSpecialKey(int key, int, int)
{
    handleSpecialKey(key);
}

// ------------------------------- instructions ------------------------------
void printControls()
{
    std::printf("=========== WHACK-A-MOLE ===========\n");
    std::printf("Goal : hit as many moles as you can in %d seconds.\n", GAME_DURATION_SECONDS);
    std::printf("Mouse: left click on a mole = hit, left click on a button.\n");
    std::printf("Keys : S / Enter = start     P = pause / resume\n");
    std::printf("       R = restart           Esc = exit\n");
    std::printf("       F1 = start / pause / resume     F5 = restart\n");
    std::printf("====================================\n");
}

} // namespace WhackGame
