/*
 * button_drawer.h  -  Person 3
 * ---------------------------------------------------------------------------
 * Draws Person 3's game interface (everything is read from the GameController):
 *
 *     - the two buttons  (Start/Pause/Resume/Play Again  and  Restart)
 *     - the SCORE panel  (score + best score, digital digits)
 *     - the TIME panel   (digital clock, turns red and blinks in the last 10 s)
 *
 * Use:  call drawGameUI(game) at the END of the display function (so it is on
 *       top of the scene), after the world projection (800 x 600, origin
 *       bottom-left) is set.  That is all that is needed.
 *
 *       drawButtons(game) is still here and still works alone, as before.
 *
 * Optional (button hover / pressed look): see the three functions at the end.
 * If they are not connected, everything still works, the buttons just do not
 * change their look under the mouse.
 * ---------------------------------------------------------------------------
 */
#ifndef BUTTON_DRAWER_H
#define BUTTON_DRAWER_H

#include "game_controller.h"
#include "input_handler.h"      // only for the type MouseToWorldFunc

namespace WhackGame
{
    // ---- drawing (call inside the display function) ----
    void drawButtons(const GameController& game);       // the 2 buttons (same as before, new look)
    void drawScorePanel(const GameController& game);    // SCORE + BEST
    void drawTimerPanel(const GameController& game);    // TIME
    void drawGameUI(const GameController& game);        // all three together

    // ---- optional: hover / pressed look of the buttons ----
    void setButtonMouseConverter(MouseToWorldFunc f);   // the same function given to bindInput
    void onMouseMotion(int x, int y);                   // glutPassiveMotionFunc + glutMotionFunc
    void onMousePressVisual(int button, int state, int x, int y);  // call inside the mouse callback
}

#endif
