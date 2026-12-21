#ifndef WHACK_INPUT_HANDLER_H
#define WHACK_INPUT_HANDLER_H

#include "game_controller.h"

namespace WhackGame
{

typedef bool (*MouseToWorldFunc)(int mouseX, int mouseY, float& worldX, float& worldY);
typedef int  (*FindMoleFunc)(float worldX, float worldY);
typedef void (*MoleHitFunc)(int holeIndex);

struct InputHooks
{
    MouseToWorldFunc mouseToWorld;
    FindMoleFunc     findMoleAt;
    MoleHitFunc      onMoleHit;
};

void bindInput(GameController* game, const InputHooks& hooks);

void onMouse(int button, int state, int x, int y);
void onKeyboard(unsigned char key, int x, int y);
void onSpecialKey(int key, int x, int y);

int  handleMouseClick(int button, int state, int x, int y);
bool handleKey(unsigned char key);
bool handleSpecialKey(int key);

void printControls();

}

#endif
