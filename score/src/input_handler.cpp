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

int handleMouseClick(int button, int state, int x, int y)
{
    if (theGame == 0 || theHooks.mouseToWorld == 0) return -1;
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return -1;

    float worldX, worldY;
    if (!theHooks.mouseToWorld(x, y, worldX, worldY))
        return -1;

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

    theGame->update();
    if (!theGame->isRunning() || theHooks.findMoleAt == 0) return -1;

    const int hole = theHooks.findMoleAt(worldX, worldY);
    if (hole < 0) return -1;

    if (!theGame->registerHit()) return -1;
    if (theHooks.onMoleHit != 0) theHooks.onMoleHit(hole);
    return hole;
}

void onMouse(int button, int state, int x, int y)
{
    handleMouseClick(button, state, x, y);
}

bool handleKey(unsigned char key)
{
    if (theGame == 0) return false;

    switch (key)
    {
    case KEY_ESCAPE:
        std::exit(0);
        return true;

    case 's': case 'S': case KEY_ENTER:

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
        theGame->primaryAction();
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

}
