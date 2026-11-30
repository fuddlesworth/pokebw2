#include "types.h"
#include "app/box/box.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/net/net_gfl_net.h"
#include "nitro/hw.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_dream_world.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "wifi/device/device_dwc_utility.h"
#include "wifi/game_sync/game_sync.h"
#include "wifi/game_sync/game_sync_event_game_sync.h"
#include "wifi/login/login.h"

// Game Sync's event phases, including its menu and child procs.
// 4, 8 and 9 are never reached
enum {
    GAME_SYNC_EVENT_FADE_OUT_FIELD = 0,
    GAME_SYNC_EVENT_CLOSE_FIELD = 1,
    GAME_SYNC_EVENT_OPEN_MENU = 2,
    GAME_SYNC_EVENT_WAIT_MENU = 3,
    GAME_SYNC_EVENT_DEFER_WIFI_SETTINGS = 5,
    GAME_SYNC_EVENT_OPEN_WIFI_SETTINGS = 6,
    GAME_SYNC_EVENT_WAIT_WIFI_SETTINGS = 7,
    GAME_SYNC_EVENT_OPEN_FIELD = 10,
    GAME_SYNC_EVENT_FADE_IN_FIELD = 11,
    GAME_SYNC_EVENT_RESTORE_FIELD_BGM = 12,
    GAME_SYNC_EVENT_END = 13,
    GAME_SYNC_EVENT_RESTART_SOUND = 14,
    GAME_SYNC_EVENT_RETURN_FROM_WIFI_SETTINGS = 15,
    GAME_SYNC_EVENT_CHECK_POKEMON = 16,
    GAME_SYNC_EVENT_OPEN_LOGIN = 17,
    GAME_SYNC_EVENT_WAIT_LOGIN = 18,
    GAME_SYNC_EVENT_OPEN_GAME_SYNC = 19,
    GAME_SYNC_EVENT_WAIT_GAME_SYNC = 20,
    GAME_SYNC_EVENT_OPEN_POKEMON_SELECTION = 21,
    GAME_SYNC_EVENT_HANDLE_POKEMON_SELECTION = 22,
    GAME_SYNC_EVENT_OPEN_LOGOUT = 23,
    GAME_SYNC_EVENT_WAIT_LOGOUT = 24,
};

GameEventReturnCode EventGameSync_Callback(GameEvent *event, u32 *state, void *data);

GameEventReturnCode EventGameSync_Callback(GameEvent *event, u32 *state, void *data) {
    EventGameSync *work = data;
    GameSystem *gsys = work->gsys;
    Field *field = GSYS_GetField(gsys);

    switch (*state) {
    case GAME_SYNC_EVENT_FADE_OUT_FIELD:
        GameEvent_ChainNext(event,
                            CallFieldMapEntranceOutTransitionDefault(gsys, field, FIELD_TRANSITION_FADE_BLACK, 0));
        (*state)++;
        break;
    case GAME_SYNC_EVENT_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, field));
        work->fromWifiSettings = FALSE;
        *state = GAME_SYNC_EVENT_OPEN_MENU;
        break;
    case GAME_SYNC_EVENT_OPEN_MENU:
        MI_CpuFill8(&work->accountInfo, 0, sizeof(work->accountInfo));
        work->hasAccountInfo = FALSE;
        GSYS_QueueProc(gsys, OVERLAY_GAME_SYNC, &GAME_SYNC_MENU_PROC_FUNCTIONS, work);
        (*state)++;
        break;
    case GAME_SYNC_EVENT_WAIT_MENU:
        if (!GSYS_GetProcManagerState(gsys)) {
            if (work->gameSyncResult == GAME_SYNC_RESULT_CONNECT) {
                *state = GAME_SYNC_EVENT_CHECK_POKEMON;
            } else if (work->gameSyncResult == GAME_SYNC_RESULT_WIFI_SETTINGS) {
                *state = GAME_SYNC_EVENT_DEFER_WIFI_SETTINGS;
            } else {
                *state = GAME_SYNC_EVENT_OPEN_FIELD;
            }
        }
        break;
    case GAME_SYNC_EVENT_DEFER_WIFI_SETTINGS:
        (*state)++;
        break;
    case GAME_SYNC_EVENT_OPEN_WIFI_SETTINGS:
        // Nintendo Wi-Fi Connection settings, which need the sound heap's memory
        work->bgm = GFL_SoundBGMGetID();
        GFL_SoundDestroyHeap();
        GSYS_QueueProc(gsys, OVERLAY_DWC_UTILITY, &DWC_UTILITY_PROC_FUNCTIONS, work);
        (*state)++;
        break;
    case GAME_SYNC_EVENT_WAIT_WIFI_SETTINGS:
        if (!GSYS_GetProcManagerState(gsys)) {
            *state = GAME_SYNC_EVENT_RESTART_SOUND;
        }
        break;
    case GAME_SYNC_EVENT_RESTART_SOUND:
        // Back from the Wi-Fi settings
        OS_EnableIrq();
        GFL_SoundInit();
        GFL_SoundBGMPlay(work->bgm, SND_CHANNEL_MASK_ALL);
        GFL_SoundBGMFadeIn(60);
        *state = GAME_SYNC_EVENT_RETURN_FROM_WIFI_SETTINGS;
        break;
    case GAME_SYNC_EVENT_RETURN_FROM_WIFI_SETTINGS:
        work->fromWifiSettings = TRUE;
        *state = GAME_SYNC_EVENT_OPEN_MENU;
        break;
    case GAME_SYNC_EVENT_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case GAME_SYNC_EVENT_FADE_IN_FIELD:
        GameEvent_ChainNext(event,
                            CallFieldMapEntranceInTransition(gsys, field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        (*state)++;
        break;
    case GAME_SYNC_EVENT_RESTORE_FIELD_BGM:
        if (work->bgmPushed) {
            GFL_SoundBGMPop();
            GFL_SoundBGMSetPaused(FALSE);
            GFL_SoundBGMFadeIn(60);
            work->bgmPushed = FALSE;
        }
        (*state)++;
        break;
    case GAME_SYNC_EVENT_END:
        return GAMEEVENT_DONE;
    case GAME_SYNC_EVENT_CHECK_POKEMON: {
        BOOL asleep =
            DreamWorldSave_IsPokemonAsleep(getDreamWorldStuffAddress(GameData_GetSaveControl(GSYS_GetGameData(gsys))));

        if (howManyNormalPokesAreInAllBoxes(GameData_GetBoxSaveAccessor(GSYS_GetGameData(gsys))) == 0 && !asleep) {
            work->gameSyncResult = GAME_SYNC_RESULT_NO_POKEMON;
            *state = GAME_SYNC_EVENT_OPEN_GAME_SYNC;
        } else {
            work->login.mode = WIFILOGIN_MODE_NORMAL;
            GFL_SoundBGMSetPaused(TRUE);
            GFL_SoundBGMPush();
            work->bgmPushed = TRUE;
            (*state)++;
        }
        break;
    }
    case GAME_SYNC_EVENT_OPEN_LOGIN:
        work->login.buffer = work->loginBuffer;
        GSYS_QueueProc(gsys, OVERLAY_WIFILOGIN, &WIFILOGIN_PROC_FUNCTIONS, &work->login);
        (*state)++;
        break;
    case GAME_SYNC_EVENT_WAIT_LOGIN:
        if (!GSYS_GetProcManagerState(gsys)) {
            if (work->login.result == WIFILOGIN_RESULT_FAILED) {
                *state = GAME_SYNC_EVENT_OPEN_FIELD;
            } else if (!DreamWorldSave_IsPokemonAsleep(getDreamWorldStuffAddress(work->save))) {
                work->gameSyncResult = GAME_SYNC_RESULT_WIFI_SETTINGS;
                *state = GAME_SYNC_EVENT_OPEN_GAME_SYNC;
            } else {
                work->gameSyncResult = GAME_SYNC_RESULT_NONE;
                *state = GAME_SYNC_EVENT_OPEN_GAME_SYNC;
            }
        }
        break;
    case GAME_SYNC_EVENT_OPEN_GAME_SYNC:
        GSYS_QueueProc(gsys, OVERLAY_GAME_SYNC, &GAME_SYNC_PROC_FUNCTIONS, work);
        (*state)++;
        break;
    case GAME_SYNC_EVENT_WAIT_GAME_SYNC:
        if (!GSYS_GetProcManagerState(gsys)) {
            if (work->gameSyncResult == GAME_SYNC_RESULT_ACCOUNT) {
                work->fromWifiSettings = FALSE;
                *state = GAME_SYNC_EVENT_OPEN_MENU;
            } else if (work->gameSyncResult == GAME_SYNC_RESULT_SELECT_POKEMON) {
                *state = GAME_SYNC_EVENT_OPEN_POKEMON_SELECTION;
            } else if (work->gameSyncResult == GAME_SYNC_RESULT_NO_POKEMON) {
                *state = GAME_SYNC_EVENT_OPEN_POKEMON_SELECTION;
            } else if (work->gameSyncResult == GAME_SYNC_RESULT_RETRY_LOGIN) {
                work->login.mode = WIFILOGIN_MODE_RETRY;
                *state = GAME_SYNC_EVENT_OPEN_LOGIN;
            } else {
                *state = GAME_SYNC_EVENT_OPEN_LOGOUT;
            }
        }
        break;
    case GAME_SYNC_EVENT_OPEN_POKEMON_SELECTION:
        // Choose the Pokemon to send to the Dream World
        work->box.gameData = GSYS_GetGameData(gsys);
        work->box.boxes = GameData_GetBoxSaveAccessor(work->box.gameData);
        work->box.party = GameData_GetParty(work->box.gameData);
        work->box.bag = GameData_GetBag(work->box.gameData);
        work->box.playerInfo = GetGameDataPlayerInfo(work->box.gameData);
        work->box.trainerData = getTrainerDataBlkAddress(GameData_GetSaveControl(work->box.gameData));
        work->box.sendableSpecies = work->sendableSpecies;
        work->box.isNationalDex = FALSE;
        work->box.mode = BOX_MODE_DREAM_WORLD;
        GSYS_QueueProcAsEvent(event, OVERLAY_BOX, &BOX_PROC_FUNCTIONS, &work->box);
        (*state)++;
        break;
    case GAME_SYNC_EVENT_HANDLE_POKEMON_SELECTION:
        if (GFL_NetErrorCheck()) {
            GFL_NetErrorMarkShown();
            GFL_NetErrorShow(0);
            work->login.mode = WIFILOGIN_MODE_RETRY;
            *state = GAME_SYNC_EVENT_OPEN_LOGIN;
        } else {
            work->boxTray = work->box.tray;
            work->boxPosition = work->box.position;
            if (work->box.tray == BOX_GET_NONE && work->box.position == BOX_GET_NONE) {
                *state = GAME_SYNC_EVENT_OPEN_LOGOUT;
            } else {
                if (work->gameSyncResult == GAME_SYNC_RESULT_NO_POKEMON) {
                    work->gameSyncResult = GAME_SYNC_RESULT_CONNECT;
                } else {
                    work->gameSyncResult = GAME_SYNC_RESULT_ACCOUNT;
                }
                *state = GAME_SYNC_EVENT_OPEN_GAME_SYNC;
            }
        }
        break;
    case GAME_SYNC_EVENT_OPEN_LOGOUT:
        work->logout.gameData = GSYS_GetGameData(gsys);
        work->logout.displayStyle = WIFILOGIN_DISPLAY_STYLE_GAME_SYNC;
        work->logout.messageStyle = WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT;
        GSYS_QueueProc(gsys, OVERLAY_WIFILOGIN, &WIFILOGOUT_PROC_FUNCTIONS, &work->logout);
        (*state)++;
        break;
    case GAME_SYNC_EVENT_WAIT_LOGOUT:
        if (!GSYS_GetProcManagerState(gsys)) {
            GSYS_TryBootGameComm(gsys);
            reg_GX_POWCNT |= REG_GX_POWCNT_DSEL_MASK;
            work->fromWifiSettings = FALSE;
            *state = GAME_SYNC_EVENT_OPEN_MENU;
            if (work->bgmPushed) {
                GFL_SoundBGMPop();
                GFL_SoundBGMSetPaused(FALSE);
                GFL_SoundBGMFadeIn(60);
                work->bgmPushed = FALSE;
            }
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}

// Called through GameEvent_CreateOverlayDelegate, by the C-Gear's Game Sync button in overlay 79
GameEvent *EventGameSync_CreateFromArgs(GameSystem *gsys, void *args) {
    return EventGameSync_Create(gsys);
}

GameEvent *EventGameSync_Create(GameSystem *gsys) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventGameSync_Callback, sizeof(EventGameSync));
    EventGameSync *work = GameEvent_GetData(event);

    work->gameData = GSYS_GetGameData(gsys);
    work->save = GameData_GetSaveControl(work->gameData);
    work->gsys = gsys;
    work->login.gameData = GSYS_GetGameData(gsys);
    work->login.displayStyle = WIFILOGIN_DISPLAY_STYLE_GAME_SYNC;
    work->login.messageStyle = WIFILOGIN_MESSAGE_STYLE_PDW_ACCOUNT;
    work->login.serviceId = WIFILOGIN_SERVICE_GAME_SYNC;
    return event;
}
