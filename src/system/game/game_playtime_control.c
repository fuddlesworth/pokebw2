#include "types.h"
#include "nitro/os.h"
#include "system/game/game_data.h"
#include "system/game/game_playtime_control.h"

// The play time count. The file's name is a guess: the ROM has no string for it

typedef struct {
    BOOL active;
    u64 lastTick;
    // The seconds counted into the play time since startTick
    u64 seconds;
    u64 startTick;
} PlayTimeControl;

static PlayTimeControl g_GameSystemTimer;

void GameSystemTimer_Disable(void) {
    g_GameSystemTimer.active = FALSE;
}

void GameSystemTimer_Start(void) {
    g_GameSystemTimer.active = TRUE;
    g_GameSystemTimer.lastTick = 0;
    g_GameSystemTimer.seconds = 0;
    g_GameSystemTimer.startTick = OS_GetTick();
}

void GameSystemTimer_Update(GameData *gameData) {
    u64 tick;
    u64 seconds;

    if (g_GameSystemTimer.active == FALSE) {
        return;
    }
    tick = OS_GetTick();
    if (tick < g_GameSystemTimer.lastTick) {
        tick += g_GameSystemTimer.lastTick;
    } else {
        g_GameSystemTimer.lastTick = tick;
    }
    seconds = OS_TicksToSeconds(tick - g_GameSystemTimer.startTick);
    if (g_GameSystemTimer.seconds < seconds) {
        GameData_UpdateTime(gameData, seconds - g_GameSystemTimer.seconds);
        if (g_GameSystemTimer.lastTick == tick) {
            g_GameSystemTimer.seconds = seconds;
        } else {
            tick = OS_GetTick();
            g_GameSystemTimer.startTick = tick;
            g_GameSystemTimer.seconds = OS_TicksToSeconds(tick);
            g_GameSystemTimer.lastTick = tick;
        }
    }
}
