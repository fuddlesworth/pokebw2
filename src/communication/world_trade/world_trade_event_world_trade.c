#include "types.h"
#include "communication/world_trade/world_trade.h"
#include "communication/world_trade/world_trade_event_world_trade.h"
#include "gfl/gfl_gf_standard.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/net/net_wifi_list.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"

typedef struct {
    u32 bgm;
    GameSystem *gsys;
    Field *field;
    WorldTradeParam param;
    // Never set here, so the field transitions are skipped
    BOOL useTransitions;
} EventWorldTrade;

// The steps of the event
enum {
    STEP_WAIT_COMM_EXIT,
    STEP_FADE_OUT,
    STEP_CLOSE_FIELD,
    STEP_START_PROC,
    STEP_WAIT_PROC,
    STEP_FADE_IN,
    STEP_END,
};

GameEventReturnCode EventWorldTrade_Callback(GameEvent *event, u32 *state, void *data);

// Called through GameEvent_CreateOverlayDelegate, by the NetConnectGTS script command
GameEvent *EventWorldTrade_CreateFromArgs(GameSystem *gsys, void *data) {
    EventWorldTradeArgs *args = data;

    return EventWorldTrade_Create(gsys, args->field, args->unused);
}

GameEvent *EventWorldTrade_Create(GameSystem *gsys, Field *field, u32 unused) {
    GameData *gameData = GSYS_GetGameData(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventWorldTrade_Callback, sizeof(EventWorldTrade));
    EventWorldTrade *work;

    if (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
        GameCommSystem_ExitRequest(GSYS_GetGameCommSystem(gsys));
    }

    work = GameEvent_GetData(event);
    MI_CpuFill8(work, 0, sizeof(EventWorldTrade));
    work->gsys = gsys;
    work->field = field;
    work->param.savedata = GameData_GetSaveControl(gameData);
    work->param.worldTrade_data = SaveControl_GetWorldTradeData(work->param.savedata);
    work->param.systemdata = getSaveAdventureDataBlk(work->param.savedata);
    work->param.myParty = SaveControl_GetPokemonPartySave(work->param.savedata);
    work->param.myBox = GameData_GetBoxSaveAccessor(gameData);
    work->param.pokedex = GameData_GetPokedex(gameData);
    work->param.wifilist = GameData_GetWifiList(gameData);
    work->param.wifihistory = getUnityTower_SurveySaveBlkAddrress(work->param.savedata);
    work->param.mystatus = SaveControl_GetPlayerInfo(work->param.savedata);
    work->param.config = getTrainerDataBlkAddress(work->param.savedata);
    work->param.record = getTrainerCardInfoBlkAddress(work->param.savedata);
    work->param.bag = GameData_GetBag(gameData);
    work->param.gsys = gsys;
    work->param.isNationalDex = PokemonDex_IsNationalObtained(work->param.pokedex);
    work->param.profileId = WifiList_GetMyGSID(work->param.wifilist);
    work->param.unk34 = 0;
    work->param.unk38 = 0;
    return event;
}

GameEventReturnCode EventWorldTrade_Callback(GameEvent *event, u32 *state, void *data) {
    EventWorldTrade *work = data;

    switch (*state) {
    case STEP_WAIT_COMM_EXIT:
        // Wait for the comm system to shut down
        if (!GameCommSystem_BootCheck(GSYS_GetGameCommSystem(work->gsys))) {
            *state = STEP_FADE_OUT;
        }
        break;
    case STEP_FADE_OUT:
        if (work->useTransitions) {
            GameEvent_ChainNext(event, CallFieldMapEntranceOutTransitionDefault(work->gsys, work->field,
                                                                                FIELD_TRANSITION_FADE_BLACK, 0));
        }
        work->bgm = GFL_SoundBGMGetID();
        GFL_SoundBGMFadeOut(6);
        *state = STEP_CLOSE_FIELD;
        break;
    case STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(work->gsys, work->field));
        *state = STEP_START_PROC;
        break;
    case STEP_START_PROC:
        GSYS_QueueProc(work->gsys, OVERLAY_WORLD_TRADE, &WORLD_TRADE_PROC_FUNCTIONS, &work->param);
        *state = STEP_WAIT_PROC;
        break;
    case STEP_WAIT_PROC:
        if (!GSYS_GetProcManagerState(work->gsys)) {
            GFL_SoundBGMPlay(work->bgm, SND_CHANNEL_MASK_ALL);
            GFL_SoundBGMFadeIn(60);
            GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(work->gsys));
            *state = STEP_FADE_IN;
        }
        break;
    case STEP_FADE_IN:
        if (work->useTransitions) {
            GameEvent_ChainNext(event, CallFieldMapEntranceInTransition(work->gsys, work->field,
                                                                        FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        }
        *state = STEP_END;
        break;
    case STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
