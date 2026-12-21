#ifndef BUTTON_DRAWER_H
#define BUTTON_DRAWER_H

#include "game_controller.h"
#include "input_handler.h"

namespace WhackGame
{

    void drawButtons(const GameController& game);
    void drawScorePanel(const GameController& game);
    void drawTimerPanel(const GameController& game);
    void drawGameUI(const GameController& game);

    void setButtonMouseConverter(MouseToWorldFunc f);
    void onMouseMotion(int x, int y);
    void onMousePressVisual(int button, int state, int x, int y);
}

#endif
