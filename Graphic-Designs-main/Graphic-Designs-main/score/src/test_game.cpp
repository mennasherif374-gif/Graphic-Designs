#include <cstdio>
#include "game_controller.h"

using namespace WhackGame;

static int fakeNowMs = 0;
static int fakeClock() { return fakeNowMs; }

static int passed = 0;
static int failed = 0;

static void checkInt(const char* name, int got, int expected)
{
    if (got == expected) {
        std::printf("PASS  %-38s %d\n", name, got);
        ++passed;
    } else {
        std::printf("FAIL  %-38s got %d, expected %d\n", name, got, expected);
        ++failed;
    }
}

static void checkText(const char* name, const char* got, const char* expected)
{
    bool same = true;
    for (int i = 0; ; ++i) {
        if (got[i] != expected[i]) { same = false; break; }
        if (got[i] == '\0') break;
    }

    if (same) {
        std::printf("PASS  %-38s %s\n", name, got);
        ++passed;
    } else {
        std::printf("FAIL  %-38s got %s, expected %s\n", name, got, expected);
        ++failed;
    }
}

int main()
{
    GameController game(fakeClock);

    std::printf("\n--- 1. before the first round ---\n");
    checkText("state",        game.getStateName(),        "READY");
    checkInt ("score",        game.getScore(),            0);
    checkInt ("time left",    game.getTimeLeftSeconds(),  30);
    checkInt ("round number", game.getRoundNumber(),      0);

    std::printf("\n--- 2. start the round ---\n");
    game.start();
    checkText("state",        game.getStateName(),        "RUNNING");
    checkText("button label", game.getPrimaryButtonLabel(), "Pause");
    checkInt ("round number", game.getRoundNumber(),      1);

    std::printf("\n--- 3. the player hits five moles ---\n");
    for (int i = 0; i < 5; ++i) {
        game.registerHit();
    }
    checkInt("score after 5 hits", game.getScore(), 5);

    std::printf("\n--- 4. ten seconds pass ---\n");
    fakeNowMs = 10000;
    game.update();
    checkInt("time left", game.getTimeLeftSeconds(), 20);

    std::printf("\n--- 5. pause, then try to score ---\n");
    game.pause();
    checkText("state", game.getStateName(), "PAUSED");
    game.registerHit();
    checkInt ("score while paused (must not change)", game.getScore(), 5);

    std::printf("\n--- 6. the pause must not eat the clock ---\n");
    fakeNowMs = 20000;
    game.update();
    checkInt("time left (must stay 20)", game.getTimeLeftSeconds(), 20);

    std::printf("\n--- 7. resume and let the time run out ---\n");
    game.resume();
    checkText("state", game.getStateName(), "RUNNING");
    fakeNowMs = 45000;
    game.update();
    checkInt ("time left",   game.getTimeLeftSeconds(), 0);
    checkText("state",       game.getStateName(),       "GAME OVER");
    checkInt ("best score",  game.getBestScore(),       5);

    std::printf("\n--- 8. play again ---\n");
    game.restart();
    checkText("state",       game.getStateName(),        "RUNNING");
    checkInt ("score",       game.getScore(),            0);
    checkInt ("time left",   game.getTimeLeftSeconds(),  30);
    checkInt ("round number",game.getRoundNumber(),      2);
    checkInt ("best score kept", game.getBestScore(),    5);

    std::printf("\n=============================================\n");
    std::printf("passed: %d   failed: %d\n", passed, failed);
    std::printf("=============================================\n\n");

    return (failed == 0) ? 0 : 1;
}
