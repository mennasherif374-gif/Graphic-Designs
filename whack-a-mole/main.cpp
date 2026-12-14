/*
 * main_test.cpp  --  TEMPORARY test driver for graphics.h / graphics.cpp
 * (NOT part of the final project; Person 4 writes the real main.cpp)
 *
 * Build: add main_test.cpp + graphics.cpp to one project, link freeglut/OpenGL.
 *   Windows (MinGW):  -lfreeglut -lopengl32 -lglu32
 *   Linux:            -lglut -lGL
 *
 * Controls:
 *   Left mouse click : whack a mole
 *   1..6             : force a mole to pop up in that hole
 *   Left/Right arrow : make it night / day  (dayFactor)
 *   P : pause    R : reset score    ESC : exit
 */
#include "graphics.h"

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cstdlib>
#include <cstdio>

using namespace WhackGfx;

// ---- test state (only for this temporary file) ----
static int      winW = 800, winH = 600;
static MoleView moles[HOLE_COUNT];
static int      moleState[HOLE_COUNT];   // 0 = hidden, 1 = rising, 2 = waiting, 3 = sinking
static int      waitFrames[HOLE_COUNT];
static float    dayFactor = 1.0f;
static int      score     = 0;
static bool     paused    = false;
static int      frameCount = 0;

static void popMole(int i)
{
    if (i < 0 || i >= HOLE_COUNT || moleState[i] != 0) return;
    moles[i].mood = MOLE_NORMAL;
    moleState[i]  = 1;
}

static void resetGame()
{
    for (int i = 0; i < HOLE_COUNT; ++i)
    {
        moles[i].raise = 0.0f;
        moles[i].mood  = MOLE_NORMAL;
        moleState[i]   = 0;
        waitFrames[i]  = 0;
    }
    score = 0;
}

// ---- text on screen (world coordinates) ----
static void drawText(float x, float y, const char* s)
{
    glRasterPos2f(x, y);
    for (; *s; ++s) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *s);
}

static void display()
{
    glClear(GL_COLOR_BUFFER_BIT);

    drawGameGraphics(moles, dayFactor);              // <-- Person 1's whole scene

    char buf[64];
    std::sprintf(buf, "Score: %d", score);
    glColor3f(0.0f, 0.0f, 0.0f);
    drawText(20.0f, 560.0f, buf);
    drawText(20.0f, 535.0f, paused ? "PAUSED (P to resume)" : "Click the moles!  1-6: pop  Left/Right: day/night");

    glutSwapBuffers();
}

static void reshape(int w, int h)
{
    winW = w; winH = h;
    setupProjection(w, h);
}

static void timer(int)
{
    if (!paused)
    {
        ++frameCount;
        if (frameCount % 50 == 0) popMole(std::rand() % HOLE_COUNT);   // random mole ~ every 0.8 s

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
    }
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

static void mouse(int button, int state, int x, int y)
{
    if (paused || button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;

    float wx, wy;
    if (!windowToWorld(x, y, winW, winH, wx, wy)) return;     // click in the black bars

    for (int i = 0; i < HOLE_COUNT; ++i)
    {
        if (moleState[i] != 0 && moles[i].mood == MOLE_NORMAL &&
            isPointOnMole(i, moles[i].raise, wx, wy))
        {
            moles[i].mood = MOLE_HIT;
            moleState[i]  = 2;
            waitFrames[i] = 25;      // stay dizzy for a moment, then sink
            ++score;
            break;
        }
    }
}

static void keyboard(unsigned char key, int, int)
{
    if (key == 27) std::exit(0);                       // ESC
    if (key == 'p' || key == 'P') paused = !paused;
    if (key == 'r' || key == 'R') resetGame();
    if (key >= '1' && key <= '6') popMole(key - '1');
}

static void special(int key, int, int)
{
    if (key == GLUT_KEY_LEFT)  dayFactor -= 0.1f;
    if (key == GLUT_KEY_RIGHT) dayFactor += 0.1f;
    if (dayFactor < 0.0f) dayFactor = 0.0f;
    if (dayFactor > 1.0f) dayFactor = 1.0f;
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(static_cast<int>(WORLD_WIDTH), static_cast<int>(WORLD_HEIGHT));
    glutCreateWindow("Whack-a-Mole - graphics test");
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    resetGame();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutTimerFunc(16, timer, 0);

    glutMainLoop();
    return 0;
}
