# Person 3 — how to connect this module to the game

For Person 4 (integration). Everything below goes into `main.cpp`.
Nothing in `score/src` has to change.

---

## 1. Add the files to the Code::Blocks project

Right click the project → **Add files**, and add these five:

```
score/src/game_controller.cpp
score/src/score_manager.cpp
score/src/timer_manager.cpp
score/src/input_handler.cpp
score/src/button_drawer.cpp
```

Then: **Project → Build options → Search directories → Compiler**, and add
`score/src` so that `#include "game_controller.h"` is found.

---

## 2. Add the three hooks

Put this after the mole arrays (`moles`, `moleState`, `waitFrames`) in `main.cpp`:

```cpp
#include "game_controller.h"
#include "input_handler.h"
#include "button_drawer.h"

static WhackGame::GameController* game = 0;

// hook 1 : mouse pixels -> world coordinates
static bool myMouseToWorld(int mouseX, int mouseY, float& wx, float& wy)
{
    return WhackGfx::windowToWorld(mouseX, mouseY, winW, winH, wx, wy);
}

// hook 2 : is there a mole to hit at this world point? return the hole, or -1
static int myFindMoleAt(float wx, float wy)
{
    for (int i = 0; i < WhackGfx::HOLE_COUNT; ++i) {
        if (moleState[i] != 0 &&
            moles[i].mood == WhackGfx::MOLE_NORMAL &&
            WhackGfx::isPointOnMole(i, moles[i].raise, wx, wy)) {
            return i;
        }
    }
    return -1;
}

// hook 3 : the point was counted, show the hit and let the mole sink
static void myOnMoleHit(int hole)
{
    moles[hole].mood = WhackGfx::MOLE_HIT;
    moleState[hole]  = 2;      // dizzy for a moment, then sinks
    waitFrames[hole] = 25;
}
```

---

## 3. Connect everything in `main()`

```cpp
game = new WhackGame::GameController();
WhackGame::InputHooks hooks = { myMouseToWorld, myFindMoleAt, myOnMoleHit };
WhackGame::bindInput(game, hooks);

glutDisplayFunc(display);
glutReshapeFunc(reshape);
glutMouseFunc(WhackGame::onMouse);          // R5  mouse
glutKeyboardFunc(WhackGame::onKeyboard);    // R4  normal keys
glutSpecialFunc(WhackGame::onSpecialKey);   // R4  special keys
glutTimerFunc(16, timer, 0);
```

---

## 4. Two calls to add to the existing functions

**In `timer()`, before `glutPostRedisplay()`** — this is what makes the clock run:

```cpp
if (game) game->update();
```

**At the very end of `display()`** — this draws the score, the time and the buttons:

```cpp
if (game) WhackGame::drawGameUI(*game);
```

---

## 5. Remove the old temporary score and pause

`main.cpp` still has its own `score` and `paused` variables from the test driver.
Delete them, and read the real values instead:

```cpp
game->getScore()        // points
game->getBestScore()    // best score
game->getTimeLeftSeconds()
game->getStateName()    // "READY" / "RUNNING" / "PAUSED" / "GAME OVER"
game->isRunning()       // Person 2 moves the moles only while this is true
```

---

## Controls after the integration

| Input | Action |
|---|---|
| Left click on a mole | hit, +1 point |
| Left click on a button | Start / Pause / Resume / Play Again |
| `S` or `Enter` | start / play again |
| `P` | pause / resume |
| `R` | restart |
| `Esc` | exit |
| `F1` | start / pause / resume / play again |
| `F5` | restart |

---

## How to prove it works before touching the graphics

Build and run `score/test/test_game.cpp` (see the comment at the top of that
file). It runs the module with a fake clock and prints 21 PASS lines.
