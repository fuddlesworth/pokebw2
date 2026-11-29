#ifndef POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_H
#define POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_H

#include "types.h"
#include "app/box/box.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"
#include "wifi/login/login.h"

// Game Sync and the Dream World account, overlay 199. Game Sync's event (field/event_gsync.h) runs the menu,
// then Game Sync itself, and the start menu's Game Sync settings run the account screens
#define OVERLAY_GAME_SYNC OVERLAY_ID(199)

// Results of the Game Sync procs
enum {
    GAME_SYNC_RESULT_NONE,
    GAME_SYNC_RESULT_ACCOUNT,
    GAME_SYNC_RESULT_CONNECT,
    GAME_SYNC_RESULT_WIFI_SETTINGS,
    GAME_SYNC_RESULT_NO_POKEMON,
    GAME_SYNC_RESULT_SELECT_POKEMON,
    GAME_SYNC_RESULT_DONE,
    GAME_SYNC_RESULT_RETRY_LOGIN,
};

// Errors of Game Sync's own, beside the server's, which the account screens share but for GAME_SYNC_ERROR_DOWNLOAD
enum {
    GAME_SYNC_ERROR_DOWNLOAD = 0xfff0,
    GAME_SYNC_ERROR_SERVICE_UNAVAILABLE,
    GAME_SYNC_ERROR_BAD_GATEWAY,
    GAME_SYNC_ERROR_HTTP,
};

// HTTP response codes, separate from the app error codes above.
enum {
    GAME_SYNC_HTTP_STATUS_BAD_GATEWAY = 502,
    GAME_SYNC_HTTP_STATUS_SERVICE_UNAVAILABLE = 503,
};

// Account-body states whose meaning is directly reported to the player.
enum {
    GAME_SYNC_ACCOUNT_STATUS_NOT_DREAMING = 1,
    GAME_SYNC_ACCOUNT_STATUS_DREAMING = 2,
};

// The answer to Game Sync's account.playstatus request. Status 0 is an account that isn't set up yet, 1 one whose
// Pokémon isn't dreaming yet and 2 one whose Pokémon is dreaming. With 0 and 4, the Pokémon and items below come back
// without the server's result, and with 4 Game Sync doesn't ask the server again
typedef struct {
    u16 status;
    u16 species;
    u16 move;
    u8 form;
    u8 sex;
    u16 items[20];
    u8 itemCounts[20];
} GameSyncAccountInfo;

// Game Sync's event work, which its procs also take as their parameter
typedef struct {
    GameSystem *gsys;
    GameData *gameData;
    SaveControl *save;
    GameSyncAccountInfo accountInfo;
    BOOL hasAccountInfo;
    u8 loginBuffer[0x174];
    // A GSYNC_RESULT_*
    u32 gameSyncResult;
    BOOL bgmPushed;
    u16 boxTray;
    u16 boxPosition;
    u32 bgm;
    // A flag for each species that can be sent to the Dream World, from Game Sync's sleepily.bitlist request
    u8 sendableSpecies[0x80];
    WifiLoginParam login;
    WifiLogoutParam logout;
    Box2Param box;
    // Whether the menu comes back from the Wi-Fi settings, which it fades in from white
    BOOL fromWifiSettings;
} EventGameSync;

// PDW_ACCOUNT_PROC_FUNCTIONS's parameter, from the start menu's Game Sync settings
typedef struct {
    GameData *gameData;
    void *loginBuffer;
    HeapID heapId;
    // PDWACC_MODE_*
    u32 mode;
    // Whether the connection was lost
    BOOL disconnected;
} PdwAccParam;

// Whether the account screens create the account or only show the Game Sync ID
enum {
    PDW_ACCOUNT_MODE_CREATE,
    PDW_ACCOUNT_MODE_SHOW_ID,
};

// The Game Sync menu (gsync_menu.c): Game Sync, the Wi-Fi settings or back
extern const GameProcFunctions GAME_SYNC_MENU_PROC_FUNCTIONS;
// The start menu's Game Sync settings, in the main program
extern const GameProcFunctions GAME_SYNC_SETTINGS_PROC_FUNCTIONS;
// Game Sync itself (gsync_state.c)
extern const GameProcFunctions GAME_SYNC_PROC_FUNCTIONS;
// The Dream World account screens (pdwacc_state.c), which the Game Sync settings start
extern const GameProcFunctions PDW_ACCOUNT_PROC_FUNCTIONS;

#endif // POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_H
