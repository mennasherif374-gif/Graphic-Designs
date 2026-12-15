/*
 * input_handler.h
 * ---------------------------------------------------------------------------
 * Whack-a-Mole  |  Person 3 : Mouse and keyboard handling
 *
 * This file does NOT include any file of the other members.  It talks to them
 * only through three small functions ("hooks") that Person 4 connects in
 * main.cpp (an example is in README.md):
 *
 *   mouseToWorld(x, y, wx, wy)  converts a GLUT mouse position to the world
 *                               coordinates (Person 1: windowToWorld).
 *   findMoleAt(wx, wy)          returns the hole number of a mole that is visible
 *                               at this point and was NOT hit yet, or -1
 *                               (Person 1 / 2 data: raise, mood, isPointOnMole).
 *   onMoleHit(hole)             optional: called after the point was counted,
 *                               so the mole can show its "hit" face and sink.
 *
 * HOW TO USE (Person 4, in main.cpp):
 *
 *     WhackGame::InputHooks hooks = { myMouseToWorld, myFindMoleAt, myOnMoleHit };
 *     WhackGame::bindInput(&game, hooks);          // once, before glutMainLoop()
 *     glutMouseFunc(WhackGame::onMouse);           // R5  mouse
 *     glutKeyboardFunc(WhackGame::onKeyboard);     // R4  normal keys
 *     glutSpecialFunc(WhackGame::onSpecialKey);    // R4  special keys (F1, F5)
 *
 * If you need extra keys of your own (for example day/night), write your own
 * callbacks and call handleKey() / handleSpecialKey() first: they return false
 * for keys that are not used here.
 *
 * CONTROLS
 *   Mouse  : left click on a mole = hit;  left click on a button.
 *   Keys   : S or Enter = start / play again     P = pause / resume
 *            R = restart                          Esc = exit
 *   Special: F1 = start / pause / resume / play again     F5 = restart
 * ---------------------------------------------------------------------------
 */
#ifndef WHACK_INPUT_HANDLER_H
#define WHACK_INPUT_HANDLER_H

#include "game_controller.h"

namespace WhackGame
{

// ---- the three hooks (function pointers) ----
typedef bool (*MouseToWorldFunc)(int mouseX, int mouseY, float& worldX, float& worldY);
typedef int  (*FindMoleFunc)(float worldX, float worldY);
typedef void (*MoleHitFunc)(int holeIndex);

struct InputHooks
{
    MouseToWorldFunc mouseToWorld;   // required: false means "outside the game area"
    FindMoleFunc     findMoleAt;     // required: -1 if no hittable mole there
    MoleHitFunc      onMoleHit;      // optional: may be 0
};

// Connects the input functions to the game and to the hooks.
void bindInput(GameController* game, const InputHooks& hooks);

// ---- GLUT callbacks: pass these directly to glutMouseFunc / glutKeyboardFunc / glutSpecialFunc ----
void onMouse(int button, int state, int x, int y);
void onKeyboard(unsigned char key, int x, int y);
void onSpecialKey(int key, int x, int y);

// ---- the same logic, with a result (used by the callbacks and by the tests) ----
// Returns the hole number of the mole that was hit, or -1 if nothing was hit.
int  handleMouseClick(int button, int state, int x, int y);
bool handleKey(unsigned char key);          // true if the key is used by the game
bool handleSpecialKey(int key);             // true if the key is used by the game

// Prints the controls in the console (instructions for the player).
void printControls();

} // namespace WhackGame

#endif // WHACK_INPUT_HANDLER_H
