
#include "graphics.h"
#include "transformations.h"
#include "raster.h"

#include "game_controller.h"
#include "input_handler.h"
#include "button_drawer.h"
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cstdlib>
#include <cstdio>

using namespace WhackGfx;

// ---- game state ----
static int      winW = 800, winH = 600;
static MoleView moles[HOLE_COUNT];
static int      moleState[HOLE_COUNT];   // 0 = hidden, 1 = rising, 2 = waiting, 3 = sinking
static int      waitFrames[HOLE_COUNT];
static float    dayFactor = 1.0f;
static int      frameCount = 0;

static float    markerAngle = 0.0f;

static WhackGame::GameController* game = 0;
static int      lastRound = -1;          // used to clear the moles when a new round starts


// hook 1 : mouse pixels -> world coordinates (returns false inside the bars)
static bool myMouseToWorld(int mouseX, int mouseY, float& wx, float& wy)
{
    return windowToWorld(mouseX, mouseY, winW, winH, wx, wy);
}

// hook 2 : is there a mole to hit at this world point? return the hole, or -1
static int myFindMoleAt(float wx, float wy)
{
    for (int i = 0; i < HOLE_COUNT; ++i)
    {
        if (moleState[i] != 0 &&
            moles[i].mood == MOLE_NORMAL &&
            isPointOnMole(i, moles[i].raise, wx, wy))
        {
            return i;
        }
    }
    return -1;
}

// hook 3 : the point was counted, show the hit and let the mole sink
static void myOnMoleHit(int hole)
{
    moles[hole].mood = MOLE_HIT;
    moleState[hole]  = 2;      // dizzy for a moment, then sinks
    waitFrames[hole] = 25;
}

---------------------------------------------------------------------------
static void popMole(int i)
{
    if (i < 0 || i >= HOLE_COUNT || moleState[i] != 0) return;
    moles[i].mood = MOLE_NORMAL;
    moleState[i]  = 1;
}

static void resetMoles()
{
    for (int i = 0; i < HOLE_COUNT; ++i)
    {
        moles[i].raise = 0.0f;
        moles[i].mood  = MOLE_NORMAL;
        moleState[i]   = 0;
        waitFrames[i]  = 0;
    }
    frameCount  = 0;
    markerAngle = 0.0f;
}

// ---- text on screen (world coordinates) : R7 ----
static void drawText(float x, float y, const char* s)
{
    glRasterPos2f(x, y);
    for (; *s; ++s) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *s);
}


static void drawMarkerOnActiveMole()
{
    int active = -1;
    float bestRaise = 0.15f;               // only mark a mole that is really out

    for (int i = 0; i < HOLE_COUNT; ++i)
    {
        if (moleState[i] != 0 && moles[i].raise > bestRaise)
        {
            bestRaise = moles[i].raise;
            active = i;
        }
    }

    if (active < 0) return;

    const Point2 c = getHoleCenter(active);
    const float markerY = c.y + moles[active].raise * MOLE_HEIGHT + 45.0f;

    WhackTf::drawSpinningMarker(c.x, markerY, markerAngle, 22.0f, 1.0f, 0.85f, 0.2f);
}

static void display()
{
    glClear(GL_COLOR_BUFFER_BIT);

    drawGameGraphics(moles, dayFactor);
    WhackRaster::drawFrameBorder(dayFactor);
    drawMarkerOnActiveMole();

    if (game)
        WhackGame::drawGameUI(*game);

    glColor3f(dayFactor > 0.45f ? 0.0f : 1.0f,
              dayFactor > 0.45f ? 0.0f : 1.0f,
              dayFactor > 0.45f ? 0.0f : 1.0f);
    drawText(300.0f, 500.0f, "Arrows: day/night    1-6: pop");

    glutSwapBuffers();
}

static void reshape(int w, int h)
{
    winW = w; winH = h;
    setupProjection(w, h);
}

static void timer(int)
{
    if (game) game->update();

    // a new round (Start / Restart) clears the board
    if (game && game->getRoundNumber() != lastRound)
    {
        lastRound = game->getRoundNumber();
        resetMoles();
    }

    const bool running = (game != 0) && game->isRunning();

    if (running)
    {
        ++frameCount;
        if (frameCount % 50 == 0) popMole(std::rand() % HOLE_COUNT);   // random mole ~ every 0.8 s
    }

    // the moles already out keep rising or sinking, so nothing freezes half way
    for (int i = 0; i < HOLE_COUNT; ++i)
    {
        switch (moleState[i])
        {
        case 1: moles[i].raise += 0.07f;
                if (moles[i].raise >= 1.0f) { moles[i].raise = 1.0f; moleState[i] = 2; waitFrames[i] = 60; }
                break;
        case 2: if (--waitFrames[i] <= 0) moleState[i] = 3;
                break;
        case 3: moles[i].raise -= 0.06f;
                if (moles[i].raise <= 0.0f) { moles[i].raise = 0.0f; moleState[i] = 0; }
                break;
        default: break;
        }
    }

    markerAngle += 4.0f;
    if (markerAngle > 360.0f) markerAngle -= 360.0f;

    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

static void keyboard(unsigned char key, int, int)
{
    if (key >= '1' && key <= '6')
    {
        popMole(key - '1');
        return;
    }
    WhackGame::handleKey(key);
}

static void special(int key, int, int)
{
    if (key == GLUT_KEY_LEFT || key == GLUT_KEY_RIGHT)
    {
        if (key == GLUT_KEY_LEFT)  dayFactor -= 0.1f;
        if (key == GLUT_KEY_RIGHT) dayFactor += 0.1f;
        if (dayFactor < 0.0f) dayFactor = 0.0f;
        if (dayFactor > 1.0f) dayFactor = 1.0f;
        return;
    }
    WhackGame::handleSpecialKey(key);
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(static_cast<int>(WORLD_WIDTH), static_cast<int>(WORLD_HEIGHT));
    glutCreateWindow("Whack-a-Mole");
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    resetMoles();

    game = new WhackGame::GameController();
    WhackGame::InputHooks hooks;
    hooks.mouseToWorld = myMouseToWorld;
    hooks.findMoleAt   = myFindMoleAt;
    hooks.onMoleHit    = myOnMoleHit;
    WhackGame::bindInput(game, hooks);
    WhackGame::setButtonMouseConverter(myMouseToWorld);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(WhackGame::onMouse);          // R5  mouse
    glutPassiveMotionFunc(WhackGame::onMouseMotion);   // button hover
    glutKeyboardFunc(keyboard);                 // R4  normal keys  (Person 4 + Person 3)
    glutSpecialFunc(special);                   // R4  special keys (Person 4 + Person 3)
    glutTimerFunc(16, timer, 0);

    WhackGame::printControls();

    glutMainLoop();
    return 0;
}
