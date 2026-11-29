// The ROM names this file gsync_state.c.
// Game Sync itself: it asks the server for the account's state, sends the Pokémon to the Dream World or gets it back
// with what it brought, downloads the C-Gear and Pokédex skins and the musical the Dream World sent, and saves. The
// name is the ROM's string, from GFL_HeapAllocate's calls and an assert. Function names are ours.

#include "types.h"
#include "constants/items.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/gfl_rtc_cache.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_state.h"
#include "gfl/save/save_backup_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "nitro/hw.h"
#include "nitro/rtc.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "pml/pml_walking_pokemon_data.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/player/player_medal_box.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_adventure.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_c_gear.h"
#include "system/save_data/save_data_dream_world.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_symbol.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_wipe.h"
#include "text/system/game_sync_menu.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/device/device_nhttp_wrapper.h"
#include "wifi/game_sync/game_sync.h"
#include "wifi/game_sync/game_sync_display.h"
#include "wifi/game_sync/game_sync_download.h"
#include "wifi/game_sync/game_sync_message.h"

#define HEAPID_GAME_SYNC 0x62

// The kinds of file Game Sync downloads
enum {
    GAME_SYNC_DOWNLOAD_CGEAR,
    GAME_SYNC_DOWNLOAD_MUSICAL,
    GAME_SYNC_DOWNLOAD_POKEDEX,
};

// The header result, separate from accountInfo.status and the special create reply 2.
enum {
    GAME_SYNC_RESPONSE_STATUS_OK = 0,
};

// The completed download kinds that index the combined-message table.
enum {
    GAME_SYNC_DOWNLOAD_FLAG_CGEAR = 1,
    GAME_SYNC_DOWNLOAD_FLAG_MUSICAL = 2,
    GAME_SYNC_DOWNLOAD_FLAG_POKEDEX = 4,
};

// The largest item ID the Dream World sends
#define GAME_SYNC_ITEM_MAX 638

// The sizes of the downloaded skins, before their CRC
#define GAME_SYNC_CGEAR_SKIN_SIZE 0x2600
#define GAME_SYNC_POKEDEX_SKIN_SIZE 0x6200
#define GAME_SYNC_MUSICAL_SIZE_MAX 0x17bf0

typedef struct GameSyncWork GameSyncWork;
typedef void (*GameSyncStateFunction)(GameSyncWork *wk);

// A Pokémon the Dream World sends to the Entree Forest
typedef struct {
    u16 species;
    u16 move;
    u8 form;
    u8 sex;
    u8 actorType;
    u8 unk7;
} GameSyncResultPokemon;

// Someone the Dream World sends to the Join Avenue
typedef struct {
    u16 name[8];
    u32 id;
    s32 profileId;
    u8 country;
    u8 province;
    u8 language;
    u8 gameVersion;
    u8 gender;
    u8 padding1D;
    u16 species;
} GameSyncResultPerson;

// What the Dream World sends back with the Pokémon
typedef struct {
    u32 id;
    GameSyncResultPokemon pokemon[10];
    u16 levels;
    u8 padding56;
    u8 musical;
    u8 cgear;
    u8 dex;
    u8 dreamWorldMode;
    u8 skipUpdate;
    u16 items[20];
    u8 itemCounts[20];
    u8 entries[5][26];
    u8 padding11A[2];
    GameSyncResultPerson people[12];
    u8 unk29C[4];
} GameSyncResult;

// The server's answer: its status, and after the header the body of the request's answer
typedef struct {
    u32 status;
    u8 padding4[0x7c];
    union {
        GameSyncResult result;
        GameSyncAccountInfo accountInfo;
        u8 sendableSpecies[0x80];
    } body;
} GameSyncResponse;

struct GameSyncWork {
    HeapID heapId;
    u8 request[4];
    GSyncDownload *download;
    PartyPkm *pkm;
    NHttpRap *http;
    GSyncDisp *disp;
    GSyncMessage *msg;
    AppTaskMenu *yesNumber;
    EventGameSync *param;
    BoxSaveAccessor *boxes;
    SaveControl *save;
    GameData *gameData;
    MusicalDistWork *musical;
    void *dreamWorldCopy;
    GameSyncResult *result;
    void *pokedexSkin;
    void *cgearSkin;
    void *auxBuffer;
    int boxTray;
    int boxPos;
    GameSyncStateFunction state;
    u8 padding54[0xc];
    int timer;
    int seTimer;
    int idleProgress;
    int levels;
    int progress;
    int frames;
    int wait;
    u32 resultId;
    int error;
    u8 padding84[0x20];
    u8 getMusical;
    u8 getCGear;
    u8 getPokedex;
    u8 downloadKind;
    u8 downloadFlags;
    u8 hasItems;
    u8 pkmTaken;
    u8 receiving;
    // Whether the Game Sync ID was shown before, from the save, and in this session
    u8 idShownSaved;
    u8 saving;
    u8 busy;
    u8 idShown;
};

static BOOL GameSync_CheckHttpStatus(GameSyncWork *wk, int status);
static BOOL GameSync_IsOnline(GameSyncWork *wk);
static BOOL GameSync_IsNewAccount(GameSyncWork *wk);
static BOOL GameSync_HasAccountPokemon(GameSyncWork *wk);
static void GameSync_SetState(GameSyncWork *wk, GameSyncStateFunction state);
static void GameSync_ChangeState(GameSyncWork *wk, GameSyncStateFunction state, int line);
static void GameSync_StateWaitFadeOut(GameSyncWork *wk);
static void GameSync_StateFadeOut(GameSyncWork *wk);
static void GameSync_StateWaitCleanup(GameSyncWork *wk);
static void GameSync_StateErrorWait(GameSyncWork *wk);
static void GameSync_StateError(GameSyncWork *wk);
static void GameSync_StateEnd(GameSyncWork *wk);
static void GameSync_StateWaitDownloadsShown(GameSyncWork *wk);
static void GameSync_StateShowDownloads(GameSyncWork *wk);
static void GameSync_StateWaitLevelUp(GameSyncWork *wk);
static void GameSync_StateWaitReceived(GameSyncWork *wk);
static void GameSync_OnPokemonAnimEnd(u32 param, fx32 frame);
static void GameSync_ReceivePokemon(GameSyncWork *wk);
static void GameSync_StateWaitReceiveSave(GameSyncWork *wk);
static void GameSync_StateWaitFinishDownload(GameSyncWork *wk);
static void GameSync_StateFinishDownload(GameSyncWork *wk);
static void GameSync_StateWaitReceiveSaveStart(GameSyncWork *wk);
static void GameSync_StateReceive(GameSyncWork *wk);
static void GameSync_StateCleanupDownload(GameSyncWork *wk);
static void GameSync_StateCGearSaved(GameSyncWork *wk);
static void GameSync_StateWaitCGearSave(GameSyncWork *wk);
static void GameSync_StateCGearDownloaded(GameSyncWork *wk);
static void GameSync_StatePokedexSaved(GameSyncWork *wk);
static void GameSync_StateWaitPokedexSave(GameSyncWork *wk);
static void GameSync_StatePokedexDownloaded(GameSyncWork *wk);
static void GameSync_StateWaitMusicalImport(GameSyncWork *wk);
static void GameSync_MusicalDownloaded(GameSyncWork *wk, int size);
static void GameSync_StateWaitDownloadCleanup(GameSyncWork *wk);
static void GameSync_StateDownloaded(GameSyncWork *wk);
static void GameSync_StateWaitFile(GameSyncWork *wk);
static void GameSync_StateGetFile(GameSyncWork *wk);
static void GameSync_StateWaitFileList(GameSyncWork *wk);
static void GameSync_StateGetFileList(GameSyncWork *wk);
static void GameSync_StateSetAttribute(GameSyncWork *wk);
static void GameSync_StateStartDownload(GameSyncWork *wk);
static void GameSync_StateNextDownload(GameSyncWork *wk);
static void GameSync_SetEntries(DreamWorldSave *dreamWorld, GameSyncResult *result);
static BOOL GameSync_SetItems(DreamWorldSave *dreamWorld, GameSyncResult *result);
static BOOL GameSync_HasItems(DreamWorldSave *dreamWorld, GameSyncResult *result);
static void GameSync_AddForestPokemon(GameSyncWork *wk, DreamWorldSave *dreamWorld, int species, int sex, int form,
                                      int move, int actorType);
static void GameSync_AddForestPokemonList(GameSyncWork *wk, DreamWorldSave *dreamWorld, GameSyncResult *result);
static void GameSync_SetFloatItems(GameSyncWork *wk, GameSyncResult *result);
static void GameSync_ReadResult(GameSyncWork *wk, DreamWorldSave *dreamWorld, GameSyncResult *result,
                                GameSyncResponse *response);
static BOOL GameSync_AreAccountItemsUnique(GameSyncWork *wk);
static void GameSync_StateWaitResult(GameSyncWork *wk);
static void GameSync_StateRequestResult(GameSyncWork *wk);
static void GameSync_StateWaitWakeMessage(GameSyncWork *wk);
static void GameSync_StateWake(GameSyncWork *wk);
static void GameSync_StateWaitTooSoon(GameSyncWork *wk);
static void GameSync_StateTooSoon(GameSyncWork *wk);
static void GameSync_StateWaitNoRoomMessage(GameSyncWork *wk);
static void GameSync_StateNoRoom(GameSyncWork *wk);
static void GameSync_StateWakeAnswer(GameSyncWork *wk);
static void GameSync_StateWakeAsk(GameSyncWork *wk);
static void GameSync_StateWakeShow(GameSyncWork *wk);
static void GameSync_StateWaitAccountMessage(GameSyncWork *wk);
static void GameSync_StateShowIdNext(GameSyncWork *wk);
static void GameSync_StateShowIdWait(GameSyncWork *wk);
static void GameSync_StateShowId(GameSyncWork *wk);
static void GameSync_StateWaitCreate(GameSyncWork *wk);
static void GameSync_StateCreate(GameSyncWork *wk);
static void GameSync_StateWaitNotDreamingMessage(GameSyncWork *wk);
static void GameSync_StateNotDreaming(GameSyncWork *wk);
static void GameSync_StateWaitDreamingNowMessage(GameSyncWork *wk);
static void GameSync_StateDreamingNow(GameSyncWork *wk);
static void GameSync_HandleAccount(GameSyncWork *wk, u16 status, GameSyncResponse *response);
static void GameSync_StateWaitAccount(GameSyncWork *wk);
static void GameSync_StateRequestAccount(GameSyncWork *wk);
static void GameSync_StateWaitNoPokemonMessage(GameSyncWork *wk);
static void GameSync_StateNoPokemon(GameSyncWork *wk);
static void GameSync_StateWaitSpeciesFlags(GameSyncWork *wk);
static void GameSync_StateCheckDate(GameSyncWork *wk);
static void GameSync_StateWaitSentMessage(GameSyncWork *wk);
static void GameSync_StateWaitSentText(GameSyncWork *wk);
static void GameSync_StateSent(GameSyncWork *wk);
static void GameSync_StateWaitSendSave(GameSyncWork *wk);
static void GameSync_StateSendSave(GameSyncWork *wk);
static void GameSync_StateWaitUpload(GameSyncWork *wk);
static void GameSync_StateUpload(GameSyncWork *wk);
static void GameSync_StateSendAnimText(GameSyncWork *wk);
static void GameSync_StateSendAnimLeave(GameSyncWork *wk);
static void GameSync_StateSendAnimJump(GameSyncWork *wk);
static void GameSync_StateSendAnimIcon(GameSyncWork *wk);
static void GameSync_StateSendShowIcon(GameSyncWork *wk);
static void GameSync_StateSend(GameSyncWork *wk);
static void GameSync_OnDwcError(void *work, int code, int errorType, int error);
static void GameSync_RestoreDreamWorld(GameSyncWork *wk);
static BOOL GameSync_PersonExists(GameSyncResultPerson *person);
static void GameSync_PersonToPlayerInfo(GameSyncResultPerson *person, PlayerInfo *info);
static void GameSync_AddJoinAvenuePeople(GameData *gameData, GameSyncResultPerson *people, HeapID heapId);
static BOOL GameSync_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL GameSync_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL GameSync_ProcExit(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions GAME_SYNC_PROC_FUNCTIONS = {
    GameSync_ProcInit,
    GameSync_ProcMain,
    GameSync_ProcExit,
};

// Returns whether the HTTP status is an error, and shows it
static BOOL GameSync_CheckHttpStatus(GameSyncWork *wk, int status) {
    switch (status) {
    case GAME_SYNC_HTTP_STATUS_SERVICE_UNAVAILABLE:
        wk->error = GAME_SYNC_ERROR_SERVICE_UNAVAILABLE;
        GameSync_ChangeState(wk, GameSync_StateError, 218);
        return TRUE;
    case GAME_SYNC_HTTP_STATUS_BAD_GATEWAY:
        wk->error = GAME_SYNC_ERROR_BAD_GATEWAY;
        GameSync_ChangeState(wk, GameSync_StateError, 222);
        return TRUE;
    default:
        if (status >= 400) {
            wk->error = GAME_SYNC_ERROR_HTTP;
            GameSync_ChangeState(wk, GameSync_StateError, 228);
            return TRUE;
        }
        return FALSE;
    }
}

static BOOL GameSync_IsOnline(GameSyncWork *wk) {
    EventGameSync *param = wk->param;

    if (param->gameSyncResult == GAME_SYNC_RESULT_CONNECT) {
        return FALSE;
    }
    if (param->hasAccountInfo && param->accountInfo.status == 4) {
        return FALSE;
    }
    if (GFL_NetIsInitialized()) {
        return TRUE;
    }
    return FALSE;
}

static BOOL GameSync_IsNewAccount(GameSyncWork *wk) {
    EventGameSync *param = wk->param;

    if (param->hasAccountInfo && param->accountInfo.status == 0) {
        return TRUE;
    }
    return FALSE;
}

static BOOL GameSync_HasAccountPokemon(GameSyncWork *wk) {
    EventGameSync *param = wk->param;

    if (param->hasAccountInfo) {
        if (param->accountInfo.status == 0) {
            return TRUE;
        }
        if (param->accountInfo.status == 4) {
            return TRUE;
        }
    }
    return FALSE;
}

static void GameSync_SetState(GameSyncWork *wk, GameSyncStateFunction state) {
    wk->state = state;
}

// Changes the state, from a line that the debug build reported
static void GameSync_ChangeState(GameSyncWork *wk, GameSyncStateFunction state, int line) {
    GameSync_SetState(wk, state);
}

static void GameSync_StateWaitFadeOut(GameSyncWork *wk) {
    if (GFL_WipeIsFinished()) {
        GameSync_ChangeState(wk, NULL, 350);
    }
}

static void GameSync_StateFadeOut(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, wk->heapId);
        GameSync_ChangeState(wk, GameSync_StateWaitFadeOut, 370);
    }
}

static void GameSync_StateWaitCleanup(GameSyncWork *wk) {
    if (GameSyncDownload_IsSucceeded(wk->download)) {
        GameSyncDownload_Free(wk->download);
        wk->download = NULL;
        GameSync_ChangeState(wk, GameSync_StateEnd, 387);
    }
}

static void GameSync_StateErrorWait(GameSyncWork *wk) {
    if (!wk->receiving && ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        if (wk->saving) {
            GameData_CancelSave(wk->gameData);
            wk->saving = FALSE;
        }
        GameSync_RestoreDreamWorld(wk);
        if (wk->download != NULL) {
            // BUG: the end replaces the wait for the download's cleanup, so the proc's exit frees the download without
            // waiting for it
#ifdef BUGFIX
            if (GameSyncDownload_Cleanup(wk->download)) {
                GameSync_ChangeState(wk, GameSync_StateWaitCleanup, 408);
            } else {
                GameSync_ChangeState(wk, GameSync_StateEnd, 410);
            }
#else
            if (GameSyncDownload_Cleanup(wk->download)) {
                GameSync_ChangeState(wk, GameSync_StateWaitCleanup, 408);
            }
            GameSync_ChangeState(wk, GameSync_StateEnd, 410);
#endif
        } else {
            GameSync_ChangeState(wk, GameSync_StateEnd, 413);
        }
    }
}

static void GameSync_StateError(GameSyncWork *wk) {
    int msgId = wk->error + 29;

    if (wk->http != NULL) {
        NHttpRap_EndRequest(wk->http);
    }
    if (wk->error == GAME_SYNC_ERROR_DOWNLOAD) {
        msgId = GameSyncMenu_Text_ErrorOccurredServerPlease_5;
    } else if (wk->error == GAME_SYNC_ERROR_SERVICE_UNAVAILABLE) {
        msgId = GameSyncMenu_Text_ServerExperiencingHighTraffic;
    } else if (wk->error == GAME_SYNC_ERROR_BAD_GATEWAY) {
        msgId = GameSyncMenu_Text_ServerUndergoingMaintenanceCan;
    } else if (wk->error == GAME_SYNC_ERROR_HTTP) {
        msgId = GameSyncMenu_Text_CommunicationErrorOccurredPlease_4;
    } else if (wk->error == 10) {
        msgId = GameSyncMenu_Text_CommunicationErrorOccurredPlease_4;
    } else if (wk->error <= 0 || wk->error >= 11) {
        msgId = GameSyncMenu_Text_CommunicationErrorOccurredPlease_4;
    }
    GameSyncMessage_ClearMessage(wk->msg);
    GameSyncDisplay_DeleteActor(wk->disp, 13);
    GameSyncMessage_LoadString(wk->msg, msgId);
    GameSyncMessage_PrintInfoAt(wk->msg, 1, 16);
    GameSync_ChangeState(wk, GameSync_StateErrorWait, 457);
}

static void GameSync_StateEnd(GameSyncWork *wk) {
    wk->param->gameSyncResult = GAME_SYNC_RESULT_DONE;
    GameSync_ChangeState(wk, GameSync_StateFadeOut, 473);
}

static void GameSync_StateWaitDownloadsShown(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        GameSync_ChangeState(wk, GameSync_StateEnd, 489);
    }
}

// Shows what was downloaded: the C-Gear skin, the musical and the Pokédex skin
static void GameSync_StateShowDownloads(GameSyncWork *wk) {
    u32 messageIds[] = { GameSyncMenu_Text_GameSync,
                         GameSyncMenu_Text_CGearSkinHas_2,
                         GameSyncMenu_Text_MusicalShowHasChanged,
                         GameSyncMenu_Text_CGearSkinHas_3,
                         GameSyncMenu_Text_PokedexSkinHasChanged,
                         GameSyncMenu_Text_CGearSkinHas_4,
                         GameSyncMenu_Text_MusicalShowHasChanged_2,
                         GameSyncMenu_Text_CGearSkinHas };

    if (wk->downloadFlags) {
        GameSyncMessage_ClearMessage(wk->msg);
        GameSyncMessage_LoadString(wk->msg, messageIds[wk->downloadFlags]);
        GameSyncMessage_PrintInfoAt(wk->msg, 1, 8);
        GameSync_ChangeState(wk, GameSync_StateWaitDownloadsShown, 512);
    } else {
        GameSync_ChangeState(wk, GameSync_StateEnd, 515);
    }
}

static void GameSync_StateWaitLevelUp(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg)) {
        wk->wait--;
        if (wk->wait <= 0) {
            if (wk->wait == 0) {
                GFL_SoundBGMPop();
                GFL_SoundBGMSetPaused(FALSE);
                GFL_SoundBGMFadeIn(6);
            }
            if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
                GameSync_ChangeState(wk, GameSync_StateShowDownloads, 539);
            }
        }
    }
}

static void GameSync_StateWaitReceived(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        if (wk->levels == 0) {
            GameSync_ChangeState(wk, GameSync_StateShowDownloads, 551);
            return;
        }
        GameSyncMessage_ClearInfo(wk->msg);
        GameSyncMessage_FormatPokemonNumber(wk->msg, GameSyncMenu_Text_HasGainedLevelS, wk->levels, wk->pkm);
        GameSyncMessage_PrintLoaded(wk->msg, FALSE);
        GFL_SoundBGMSetPaused(TRUE);
        GFL_SoundBGMPush();
        GFL_SoundBGMPlay(SEQ_ME_LVUP, SND_CHANNEL_MASK_ALL);
        wk->wait = 180;
        GameSync_ChangeState(wk, GameSync_StateWaitLevelUp, 562);
    }
}

static void GameSync_OnPokemonAnimEnd(u32 param, fx32 frame) {
    GameSyncWork *wk = (GameSyncWork *)param;

    GameSyncDisplay_SetActorSequence(wk->disp, 0, 0);
    GameSyncDisplay_CreateActor(wk->disp, 12);
    GameSyncDisplay_PokemonIconSequence2(wk->disp);
}

// Takes the Pokémon back from the Dream World into the first free box slot, with the levels it gained
static void GameSync_ReceivePokemon(GameSyncWork *wk) {
    DreamWorldSave *dreamWorld = getDreamWorldStuffAddress(wk->save);

    if (wk->pkm != NULL) {
        GFL_HeapFree(wk->pkm);
        wk->pkm = NULL;
    }
    if (BoxSaveAccessor_GetNextFreeBoxSlot(wk->boxes, &wk->boxTray, &wk->boxPos)) {
        PartyPkm *pkm = GFL_HeapAllocate(wk->heapId, PokemonParty_GetPkmRawSize(), TRUE, "gsync_state.c", 597);
        u32 size = PokemonParty_GetPkmRawSize();

        MI_CpuCopy8(DreamWorldSave_GetPkm(dreamWorld), pkm, size);
        if (wk->levels != 0) {
            int level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);

            if (level == 100) {
                wk->levels = 0;
            }
            if (level + wk->levels > 100) {
                wk->levels = 100 - level;
                level = 100;
            } else {
                level = level + wk->levels;
            }
            setLevel(pkm, level);
        }
        BoxSaveAccessor_InsertPkm(wk->boxes, PokemonParty_ToBoxPkm(pkm));
        wk->pkm = pkm;
        DreamWorldSave_SetPokemonAsleep(dreamWorld, FALSE);
        DreamWorldSave_SetLastResultID(dreamWorld, wk->resultId);
        MedalBox_GiveMedal(SaveControl_GetMedalBox(wk->save), 232);
    }
}

static void GameSync_StateWaitReceiveSave(GameSyncWork *wk) {
    CellActorCallback callback;

    getDreamWorldStuffAddress(wk->save);
    if (GameData_UpdateSave(wk->gameData) == SAVE_RESULT_OK) {
        wk->saving = FALSE;
        wk->receiving = FALSE;
        wk->busy = FALSE;
        JoinAvenue_RecordActivity(28);
        GameSyncMessage_ClearMessage(wk->msg);
        GameSyncMessage_FormatPokemonNumber(wk->msg, GameSyncMenu_Text_HasWokenUp_2, 0, wk->pkm);
        GameSyncMessage_PrintInfoAt(wk->msg, 1, 4);
        GameSyncDisplay_CreateActor(wk->disp, 0);
        GameSyncDisplay_SetActorSequence(wk->disp, 6, 7);
        GameSyncDisplay_SetActorSequence(wk->disp, 0, 1);
        GameSyncDisplay_DeleteActor(wk->disp, 13);
        callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
        callback.param = (u32)wk;
        callback.func = GameSync_OnPokemonAnimEnd;
        GameSyncDisplay_SetActorCallback(wk->disp, 0, &callback);
        GameSyncDisplay_StartFade(wk->disp, FALSE);
        GameSyncDisplay_CreatePokemonIcon(wk->disp, PokemonParty_GetBoxPkm(wk->pkm), CELL_ACTOR_SURFACE_MAIN);
        GameSyncDisplay_PokemonIconSequence1(wk->disp);
        GFL_SoundSEPlay(SEQ_SE_SYS_25);
        GameSync_ChangeState(wk, GameSync_StateWaitReceived, 686);
    }
}

static void GameSync_StateWaitFinishDownload(GameSyncWork *wk) {
    int status = NHttpRap_GetStatus(wk->http);

    if (!GameSync_CheckHttpStatus(wk, status) && NHttpRap_Poll(wk->http) == 0) {
        NHttpRap_GetAnswer(wk->http);
        getDreamWorldStuffAddress(wk->save);
        wk->busy = TRUE;
        GameSync_ChangeState(wk, GameSync_StateWaitReceiveSave, 711);
    }
}

static void GameSync_StateFinishDownload(GameSyncWork *wk) {
    if (wk->wait != 0) {
        wk->wait--;
        return;
    }
    if (GFL_NetIsInitialized() && NHttpRap_SendRequest(NHTTP_RAP_REQUEST_SAVEDATA_DOWNLOAD_FINISH, wk->http)) {
        wk->request[0] = 1;
        wk->request[1] = 0;
        NHTTPSetPostDataRaw(NHttpRap_GetConnection(wk->http), wk->request, sizeof(wk->request));
        if (NHttpRap_StartRequest(wk->http) == 0) {
            GameSync_ChangeState(wk, GameSync_StateWaitFinishDownload, 743);
        }
    }
}

static void GameSync_StateWaitReceiveSaveStart(GameSyncWork *wk) {
    if (wk->progress < 100) {
        wk->progress++;
    }
    GameSyncDisplay_SetProgress(wk->disp, wk->progress);
    if (GameData_UpdateSave(wk->gameData) == SAVE_RESULT_LAST) {
        wk->wait = GFL_RandomLC(190);
        GameSync_ChangeState(wk, GameSync_StateFinishDownload, 768);
    }
}

// Takes the Pokémon back and stores what it brought, then saves
static void GameSync_StateReceive(GameSyncWork *wk) {
    DreamWorldSave *dreamWorld = getDreamWorldStuffAddress(wk->save);

    wk->receiving = TRUE;
    GameSync_ReceivePokemon(wk);
    if (!GameSync_HasAccountPokemon(wk)) {
        GameSync_SetItems(dreamWorld, wk->result);
        GameSync_AddForestPokemonList(wk, dreamWorld, wk->result);
        GameSync_SetEntries(dreamWorld, wk->result);
        DreamWorldSave_SetMode(dreamWorld, wk->result->dreamWorldMode);
        GameSync_AddJoinAvenuePeople(wk->gameData, wk->result->people, wk->heapId);
    } else {
        int i;
        GameSyncAccountInfo *info = &wk->param->accountInfo;

        GameSync_AddForestPokemon(wk, dreamWorld, info->species, info->sex, info->form, info->move, GFL_RandomLC(8));
        for (i = 0; i < 20; i++) {
            DreamWorldSave_SetItem(dreamWorld, i, info->items[i], info->itemCounts[i]);
        }
    }
    wk->saving = TRUE;
    GameData_StartSave(wk->gameData);
    GameSync_ChangeState(wk, GameSync_StateWaitReceiveSaveStart, 814);
}

static void GameSync_StateCleanupDownload(GameSyncWork *wk) {
    if (GameSyncDownload_Cleanup(wk->download)) {
        GameSync_ChangeState(wk, GameSync_StateWaitDownloadCleanup, 822);
        return;
    }
    wk->error = GAME_SYNC_ERROR_DOWNLOAD;
    GameSync_ChangeState(wk, GameSync_StateError, 826);
}

static void GameSync_StateCGearSaved(GameSyncWork *wk) {
    wk->getCGear = FALSE;
    GFL_HeapFree(wk->cgearSkin);
    wk->busy = FALSE;
    wk->cgearSkin = NULL;
    GameSync_ChangeState(wk, GameSync_StateCleanupDownload, 837);
}

static void GameSync_StateWaitCGearSave(GameSyncWork *wk) {
    SaveControl *save = GameData_GetSaveControl(wk->gameData);

    if (GameData_UpdateSaveBlock(wk->gameData, SAVE_EXTRA_ID_CGEAR_PICTURE) == SAVE_RESULT_OK) {
        freeIntermediateSaveExtraBlksAfterLoad2(save, SAVE_EXTRA_ID_CGEAR_PICTURE);
        CGearSettings_SetSkinValid(CGearSettings_GetFromSave(save), TRUE);
        GameSync_ChangeState(wk, GameSync_StateCGearSaved, 848);
    }
}

static void GameSync_StateCGearDownloaded(GameSyncWork *wk) {
    SaveControl *save = GameData_GetSaveControl(wk->gameData);
    u8 *buffer = GameSyncDownload_GetBuffer(wk->download);
    u16 crc = getCRC16(buffer, GAME_SYNC_CGEAR_SKIN_SIZE);
    u8 *skin;

    if (crc != *(u16 *)(buffer + GAME_SYNC_CGEAR_SKIN_SIZE)) {
        wk->error = GAME_SYNC_ERROR_DOWNLOAD;
        GameSync_ChangeState(wk, GameSync_StateError, 866);
        return;
    }
    wk->busy = TRUE;
    skin = GFL_HeapAllocate(wk->heapId, 0x2800, FALSE, "gsync_state.c", 871);
    wk->cgearSkin = skin;
    SaveControl_LoadExtraBlock(save, SAVE_EXTRA_ID_CGEAR_PICTURE, wk->heapId, skin, 0x2800);
    MI_CpuCopy8(buffer, skin, GAME_SYNC_CGEAR_SKIN_SIZE);
    CGearSettings_SetSkinCrc(CGearSettings_GetFromSave(save), crc);
    GameData_StartSaveBlock(wk->gameData, SAVE_EXTRA_ID_CGEAR_PICTURE);
    GameSync_ChangeState(wk, GameSync_StateWaitCGearSave, 882);
}

static void GameSync_StatePokedexSaved(GameSyncWork *wk) {
    wk->getPokedex = FALSE;
    GFL_HeapFree(wk->pokedexSkin);
    wk->busy = FALSE;
    wk->pokedexSkin = NULL;
    GameSync_ChangeState(wk, GameSync_StateCleanupDownload, 893);
}

static void GameSync_StateWaitPokedexSave(GameSyncWork *wk) {
    SaveControl *save = GameData_GetSaveControl(wk->gameData);

    if (GameData_UpdateSaveBlock(wk->gameData, SAVE_EXTRA_ID_POKEDEX_SKIN) == SAVE_RESULT_OK) {
        freeIntermediateSaveExtraBlksAfterLoad2(save, SAVE_EXTRA_ID_POKEDEX_SKIN);
        GameSync_ChangeState(wk, GameSync_StatePokedexSaved, 903);
    }
}

static void GameSync_StatePokedexDownloaded(GameSyncWork *wk) {
    SaveControl *save = GameData_GetSaveControl(wk->gameData);
    u8 *buffer = GameSyncDownload_GetBuffer(wk->download);
    u16 crc = getCRC16(buffer, GAME_SYNC_POKEDEX_SKIN_SIZE);

    if (crc != *(u16 *)(buffer + GAME_SYNC_POKEDEX_SKIN_SIZE)) {
        wk->error = GAME_SYNC_ERROR_DOWNLOAD;
        GameSync_ChangeState(wk, GameSync_StateError, 917);
        return;
    }
    wk->busy = TRUE;
    wk->pokedexSkin = GFL_HeapAllocate(wk->heapId, 0x6800, FALSE, "gsync_state.c", 922);
    SaveControl_LoadExtraBlock(save, SAVE_EXTRA_ID_POKEDEX_SKIN, wk->heapId, wk->pokedexSkin, 0x6800);
    MI_CpuCopy8(buffer, wk->pokedexSkin, GAME_SYNC_POKEDEX_SKIN_SIZE);
    PokedexSkinSave_SetValid(wk->pokedexSkin, TRUE);
    GameData_StartSaveBlock(wk->gameData, SAVE_EXTRA_ID_POKEDEX_SKIN);
    GameSync_ChangeState(wk, GameSync_StateWaitPokedexSave, 928);
}

static void GameSync_StateWaitMusicalImport(GameSyncWork *wk) {
    if (MusicalDistribution_WriteStep(wk->musical)) {
        wk->busy = FALSE;
        wk->musical = NULL;
        GameSync_ChangeState(wk, GameSync_StateCleanupDownload, 939);
    }
}

// Checks the musical's CRC, after it at the end of the file, and imports it
static void GameSync_MusicalDownloaded(GameSyncWork *wk, int size) {
    u16 *buffer;
    int crcIndex;
    u16 crc;

    wk->getMusical = FALSE;
    buffer = GameSyncDownload_GetBuffer(wk->download);
    crcIndex = size / 2;
    if (size > GAME_SYNC_MUSICAL_SIZE_MAX) {
        wk->error = GAME_SYNC_ERROR_DOWNLOAD;
        GameSync_ChangeState(wk, GameSync_StateError, 956);
        return;
    }
    crc = getCRC16(buffer, size);
    if (crc != buffer[crcIndex]) {
        wk->error = GAME_SYNC_ERROR_DOWNLOAD;
        GameSync_ChangeState(wk, GameSync_StateError, 962);
        return;
    }
    wk->busy = TRUE;
    wk->musical = MusicalDistribution_StartWrite(wk->gameData, buffer, size, wk->heapId);
    GameSync_ChangeState(wk, GameSync_StateWaitMusicalImport, 968);
}

static void GameSync_StateWaitDownloadCleanup(GameSyncWork *wk) {
    if (GameSyncDownload_IsSucceeded(wk->download)) {
        if (GameSyncDownload_IsFailed(wk->download)) {
            wk->error = GAME_SYNC_ERROR_DOWNLOAD;
            GameSync_ChangeState(wk, GameSync_StateError, 981);
            return;
        }
        GameSyncDownload_Free(wk->download);
        wk->download = NULL;
        if (wk->progress < 100) {
            wk->progress += 10;
        }
        GameSyncDisplay_SetProgress(wk->disp, wk->progress);
        GameSync_ChangeState(wk, GameSync_StateNextDownload, 994);
    }
}

static void GameSync_StateDownloaded(GameSyncWork *wk) {
    switch (wk->downloadKind) {
    case GAME_SYNC_DOWNLOAD_CGEAR:
        GameSync_ChangeState(wk, GameSync_StateCGearDownloaded, 1002);
        break;
    case GAME_SYNC_DOWNLOAD_MUSICAL:
        GameSync_MusicalDownloaded(wk, GameSyncDownload_GetFileSize(wk->download) - 2);
        break;
    case GAME_SYNC_DOWNLOAD_POKEDEX:
        GameSync_ChangeState(wk, GameSync_StatePokedexDownloaded, 1010);
        break;
    }
}

static void GameSync_StateWaitFile(GameSyncWork *wk) {
    if (GameSyncDownload_IsFailed(wk->download)) {
        wk->error = GAME_SYNC_ERROR_DOWNLOAD;
        GameSync_ChangeState(wk, GameSync_StateError, 1022);
        return;
    }
    if (GameSyncDownload_IsSucceeded(wk->download)) {
        GameSyncDownload_ResetTimer(wk->download);
        GameSync_ChangeState(wk, GameSync_StateDownloaded, 1033);
    }
}

static void GameSync_StateGetFile(GameSyncWork *wk) {
    if (GameSyncDownload_GetFile(wk->download)) {
        GameSync_ChangeState(wk, GameSync_StateWaitFile, 1042);
        return;
    }
    wk->error = GAME_SYNC_ERROR_DOWNLOAD;
    GameSync_ChangeState(wk, GameSync_StateError, 1046);
}

static void GameSync_StateWaitFileList(GameSyncWork *wk) {
    if (GameSyncDownload_IsFailed(wk->download)) {
        wk->error = GAME_SYNC_ERROR_DOWNLOAD;
        GameSync_ChangeState(wk, GameSync_StateError, 1055);
        return;
    }
    if (GameSyncDownload_IsSucceeded(wk->download)) {
        if (GameSyncDownload_GetFileSize(wk->download) == 0) {
            wk->error = GAME_SYNC_ERROR_DOWNLOAD;
            GameSync_ChangeState(wk, GameSync_StateError, 1064);
            return;
        }
        GameSyncDownload_ResetTimer(wk->download);
        GameSync_ChangeState(wk, GameSync_StateGetFile, 1070);
    }
}

static void GameSync_StateGetFileList(GameSyncWork *wk) {
    if (GameSyncDownload_GetFileList(wk->download)) {
        GameSync_ChangeState(wk, GameSync_StateWaitFileList, 1078);
        return;
    }
    wk->error = GAME_SYNC_ERROR_DOWNLOAD;
    GameSync_ChangeState(wk, GameSync_StateError, 1082);
}

static void GameSync_StateSetAttribute(GameSyncWork *wk) {
    if (GameSyncDownload_IsSucceeded(wk->download)) {
        if (GameSyncDownload_IsFailed(wk->download)) {
            wk->error = GAME_SYNC_ERROR_DOWNLOAD;
            GameSync_ChangeState(wk, GameSync_StateError, 1093);
            return;
        }
        switch (wk->downloadKind) {
        case GAME_SYNC_DOWNLOAD_CGEAR:
            if (GameSyncDownload_SetAttribute(wk->download, "CGEAR2_E", wk->getCGear)) {
                GameSync_ChangeState(wk, GameSync_StateGetFileList, 1100);
                return;
            }
            wk->error = GAME_SYNC_ERROR_DOWNLOAD;
            GameSync_ChangeState(wk, GameSync_StateError, 1104);
            return;
        case GAME_SYNC_DOWNLOAD_MUSICAL:
            if (GameSyncDownload_SetAttribute(wk->download, "MUSICAL_E", wk->getMusical)) {
                GameSync_ChangeState(wk, GameSync_StateGetFileList, 1109);
                return;
            }
            wk->error = GAME_SYNC_ERROR_DOWNLOAD;
            GameSync_ChangeState(wk, GameSync_StateError, 1113);
            return;
        case GAME_SYNC_DOWNLOAD_POKEDEX:
            if (GameSyncDownload_SetAttribute(wk->download, "ZUKAN_E", wk->getPokedex)) {
                GameSync_ChangeState(wk, GameSync_StateGetFileList, 1118);
                return;
            }
            wk->error = GAME_SYNC_ERROR_DOWNLOAD;
            GameSync_ChangeState(wk, GameSync_StateError, 1122);
            return;
        }
    }
}

static void GameSync_StateStartDownload(GameSyncWork *wk) {
    switch (wk->downloadKind) {
    case GAME_SYNC_DOWNLOAD_CGEAR:
        wk->download = GameSyncDownload_Create(wk->heapId, CGearPictureSave_GetSize() + 4);
        break;
    case GAME_SYNC_DOWNLOAD_MUSICAL:
        wk->download = GameSyncDownload_Create(wk->heapId, 0x20000);
        break;
    case GAME_SYNC_DOWNLOAD_POKEDEX:
        wk->download = GameSyncDownload_Create(wk->heapId, PokedexSkinSave_GetSize() + 4);
        break;
    }
    if (GameSyncDownload_Init(wk->download)) {
        GameSync_ChangeState(wk, GameSync_StateSetAttribute, 1149);
        return;
    }
    wk->error = GAME_SYNC_ERROR_DOWNLOAD;
    GameSync_ChangeState(wk, GameSync_StateError, 1153);
}

// Downloads the next of the files the Dream World sent, or takes the Pokémon back once they are done
static void GameSync_StateNextDownload(GameSyncWork *wk) {
    if (wk->getCGear) {
        wk->downloadKind = GAME_SYNC_DOWNLOAD_CGEAR;
        GameSync_ChangeState(wk, GameSync_StateStartDownload, 1162);
    } else if (wk->getMusical) {
        wk->downloadKind = GAME_SYNC_DOWNLOAD_MUSICAL;
        GameSync_ChangeState(wk, GameSync_StateStartDownload, 1167);
    } else if (wk->getPokedex) {
        wk->downloadKind = GAME_SYNC_DOWNLOAD_POKEDEX;
        GameSync_ChangeState(wk, GameSync_StateStartDownload, 1172);
    } else {
        GameSync_ChangeState(wk, GameSync_StateReceive, 1175);
    }
}

// Stores the result's entries, if they changed
static void GameSync_SetEntries(DreamWorldSave *dreamWorld, GameSyncResult *result) {
    BOOL changed = FALSE;
    int i;

    for (i = 0; i < 5; i++) {
        if (GFL_STD_MemCmp(DreamWorldSave_GetResult(dreamWorld, i), result->entries[i], sizeof(result->entries[i])) !=
            0) {
            changed = TRUE;
            break;
        }
    }
    if (changed) {
        for (i = 0; i < 5; i++) {
            DreamWorldSave_SetResult(dreamWorld, i, result->entries[i]);
        }
        DreamWorldSave_SetResultIndex(dreamWorld, DREAM_WORLD_RESULT_INDEX_NONE);
    }
}

static BOOL GameSync_SetItems(DreamWorldSave *dreamWorld, GameSyncResult *result) {
    BOOL any = FALSE;
    int i;

    for (i = 0; i < 20; i++) {
        u16 item = result->items[i];

        if (item != ITEM_NONE && item <= GAME_SYNC_ITEM_MAX) {
            DreamWorldSave_SetItem(dreamWorld, i, item, result->itemCounts[i]);
            any = TRUE;
        }
    }
    return any;
}

static BOOL GameSync_HasItems(DreamWorldSave *dreamWorld, GameSyncResult *result) {
    BOOL any = FALSE;
    int i;

    for (i = 0; i < 20; i++) {
        u16 item = result->items[i];

        if (item != ITEM_NONE && item <= GAME_SYNC_ITEM_MAX) {
            any = TRUE;
        }
    }
    return any;
}

// Puts a Pokémon from the Dream World in the Entree Forest, if it has an overworld model
static void GameSync_AddForestPokemon(GameSyncWork *wk, DreamWorldSave *dreamWorld, int species, int sex, int form,
                                      int move, int actorType) {
    u8 forestActorType = actorType;

    if (species != SPECIES_NONE && species <= SPECIES_GENESECT) {
        TPokeData *data = LoadWalkingPokemonData(wk->heapId);
        int kind = SYMBOL_KIND_FREE_SMALL;
        u8 sanitized = PML_PkmSanitizeForme(species, form);
        u32 sexRatio = PML_PersonalGetParamSingle(species, sanitized, PERSONAL_SEX_RATIO);
        u8 modelForm = PML_PkmGetSpriteForme(species, sanitized);

        switch (sexRatio) {
        case GENDER_RATIO_MALE_ONLY:
            sex = GENDER_MALE;
            break;
        case GENDER_RATIO_FEMALE_ONLY:
            sex = GENDER_FEMALE;
            break;
        case GENDER_RATIO_GENDERLESS:
            sex = GENDER_UNKNOWN;
            break;
        default:
            if (sex > GENDER_FEMALE) {
                sex = GFL_RandomLC(2);
            }
            break;
        }
        if (IsFieldPokemonSpriteHugeBillboard(wk->gameData, data, species, sex, modelForm)) {
            kind = SYMBOL_KIND_FREE_LARGE;
        }
        if (forestActorType > 8) {
            forestActorType = 0;
        }
        if (GetFieldPokemonActorLUTIndex_(data, species, sex, modelForm) != WALKING_POKEMON_INDEX_NONE) {
            SymbolSave_AddPokemon(getAreaNPCData(wk->save), species, move, sex, modelForm, forestActorType, kind);
        }
        FreeWalkingPokemonData(data);
    }
}

static void GameSync_AddForestPokemonList(GameSyncWork *wk, DreamWorldSave *dreamWorld, GameSyncResult *result) {
    int i;

    for (i = 0; i < 10; i++) {
        if (result->pokemon[i].species == SPECIES_NONE) {
            break;
        }
        GameSync_AddForestPokemon(wk, dreamWorld, result->pokemon[i].species, result->pokemon[i].sex,
                                  result->pokemon[i].form, result->pokemon[i].move, result->pokemon[i].actorType);
    }
}

static void GameSync_SetFloatItems(GameSyncWork *wk, GameSyncResult *result) {
    int i;

    for (i = 0; i < 20; i++) {
        u16 item = result->items[i];

        if (item != ITEM_NONE && result->itemCounts[i] != 0 && item <= GAME_SYNC_ITEM_MAX) {
            GameSyncDisplay_SetFloatItem(wk->disp, i, item);
        }
    }
}

static void GameSync_ReadResult(GameSyncWork *wk, DreamWorldSave *dreamWorld, GameSyncResult *result,
                                GameSyncResponse *response) {
    int i;

    if (response->status != GAME_SYNC_RESPONSE_STATUS_OK) {
        wk->error = response->status;
        GameSync_ChangeState(wk, GameSync_StateError, 1323);
        return;
    }
    if (!result->skipUpdate && result->id != DreamWorldSave_GetLastResultID(dreamWorld)) {
        wk->resultId = result->id;
        wk->getMusical = result->musical;
        wk->getCGear = result->cgear;
        wk->getPokedex = result->dex;
        wk->levels = result->levels;
        if (wk->getCGear) {
            wk->downloadFlags |= GAME_SYNC_DOWNLOAD_FLAG_CGEAR;
        }
        if (wk->getMusical) {
            wk->downloadFlags |= GAME_SYNC_DOWNLOAD_FLAG_MUSICAL;
        }
        if (wk->getPokedex) {
            wk->downloadFlags |= GAME_SYNC_DOWNLOAD_FLAG_POKEDEX;
        }
        for (i = 0; i < 10; i++) {
            if (result->pokemon[i].species == SPECIES_NONE) {
                break;
            }
            GameSyncDisplay_SetFloatPokemon(wk->disp, i + GAME_SYNC_DISPLAY_FLOAT_ITEM_COUNT,
                                            result->pokemon[i].species, result->pokemon[i].form,
                                            result->pokemon[i].sex);
        }
        wk->hasItems = GameSync_HasItems(dreamWorld, result);
        GameSync_SetFloatItems(wk, result);
        GameSyncDisplay_LoadFloatGraphics(wk->disp);
    } else {
        wk->hasItems = FALSE;
    }
    GameSync_StateNextDownload(wk);
}

static BOOL GameSync_AreAccountItemsUnique(GameSyncWork *wk) {
    int i;
    int j;
    GameSyncAccountInfo *info;

    getDreamWorldStuffAddress(wk->save);
    info = &wk->param->accountInfo;
    for (i = 0; i < 20; i++) {
        for (j = i + 1; j < 20; j++) {
            if (info->items[i] != ITEM_NONE && info->items[j] == info->items[i]) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

static void GameSync_StateWaitResult(GameSyncWork *wk) {
    if (GameSync_IsOnline(wk) && !GameSync_HasAccountPokemon(wk)) {
        if (wk->progress < 30) {
            wk->progress++;
        }
        GameSyncDisplay_SetProgress(wk->disp, wk->progress);
        if (!GameSync_CheckHttpStatus(wk, NHttpRap_GetStatus(wk->http)) && NHttpRap_Poll(wk->http) == 0) {
            GameSyncResponse *response = NHttpRap_GetAnswer(wk->http);
            DreamWorldSave *dreamWorld = getDreamWorldStuffAddress(wk->save);
            GameSyncResult *result = &response->body.result;

            wk->result = GFL_HeapAllocate(wk->heapId, sizeof(GameSyncResult), TRUE, "gsync_state.c", 1438);
            MI_CpuCopy8(result, wk->result, sizeof(GameSyncResult));
            GameSync_ReadResult(wk, dreamWorld, result, response);
        }
        return;
    }
    wk->frames++;
    if (wk->progress < 30) {
        wk->progress++;
    }
    if (wk->frames == 360) {
        GameSyncMessage_LoadString(wk->msg, GameSyncMenu_Text_MustSetUpGame);
        GameSyncMessage_PrintInfo(wk->msg);
    } else if (wk->frames == 720) {
        GameSyncMessage_LoadString(wk->msg, GameSyncMenu_Text_PleaseReadInstructionBooklet);
        GameSyncMessage_PrintInfo(wk->msg);
    } else if (wk->frames == 1080) {
        if (GameSync_IsNewAccount(wk)) {
            GameSyncMessage_ClearInfo(wk->msg);
        }
        if (GameSync_AreAccountItemsUnique(wk)) {
            GameSync_ChangeState(wk, GameSync_StateReceive, 1463);
        } else {
            wk->error = 9;
            GameSync_ChangeState(wk, GameSync_StateError, 1468);
        }
    }
    GameSyncDisplay_SetProgress(wk->disp, wk->progress);
}

static void GameSync_StateRequestResult(GameSyncWork *wk) {
    if (GameSync_IsOnline(wk) && !GameSync_HasAccountPokemon(wk)) {
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_SAVEDATA_DOWNLOAD, wk->http) &&
            NHttpRap_StartRequest(wk->http) == 0) {
            GameSync_ChangeState(wk, GameSync_StateWaitResult, 1480);
        }
        return;
    }
    if (GameSync_IsNewAccount(wk)) {
        wk->frames = 0;
        GameSyncMessage_LoadString(wk->msg, GameSyncMenu_Text_CanLetPokemonPlay);
        GameSyncMessage_PrintInfo(wk->msg);
    } else {
        wk->frames = 1070;
    }
    GameSync_ChangeState(wk, GameSync_StateWaitResult, 1493);
}

static void GameSync_StateWaitWakeMessage(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg)) {
        GameSync_ChangeState(wk, GameSync_StateRequestResult, 1502);
    }
}

static void GameSync_StateWake(GameSyncWork *wk) {
    GameSyncMessage_PrintStream(wk->msg, GameSyncMenu_Text_PokemonBeingWokenUp);
    GameSyncMessage_StartWaitIcon(wk->msg);
    GameSyncDisplay_DeleteActor(wk->disp, 8);
    GameSyncDisplay_StartWave(wk->disp);
    GameSyncDisplay_StartFade(wk->disp, TRUE);
    GameSyncDisplay_SetActorSequence(wk->disp, 6, 5);
    GameSyncDisplay_CreateActor(wk->disp, 0);
    GameSyncDisplay_CreateActor(wk->disp, 12);
    GameSyncDisplay_CreateActor(wk->disp, 13);
    GFL_SoundSEPlay(SEQ_SE_SYS_24);
    GameSync_ChangeState(wk, GameSync_StateWaitWakeMessage, 1523);
}

static void GameSync_StateWaitTooSoon(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        GameSync_ChangeState(wk, GameSync_StateEnd, 1536);
    }
}

static void GameSync_StateTooSoon(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg)) {
        GameSyncMessage_PrintStream(wk->msg, GameSyncMenu_Text_GameSyncHasRun);
        GameSync_ChangeState(wk, GameSync_StateWaitTooSoon, 1550);
    }
}

static void GameSync_StateWaitNoRoomMessage(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        GameSync_ChangeState(wk, GameSync_StateEnd, 1561);
    }
}

static void GameSync_StateNoRoom(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg)) {
        GameSyncMessage_PrintStream(wk->msg, GameSyncMenu_Text_PcFullMustHave);
        GameSync_ChangeState(wk, GameSync_StateWaitNoRoomMessage, 1574);
    }
}

// Whether to wake the Pokémon, with the sound of its sleep
static void GameSync_StateWakeAnswer(GameSyncWork *wk) {
    if (wk->seTimer % 110 == 0) {
        GFL_SoundSEPlay(SEQ_SE_SYS_26);
    }
    wk->seTimer++;
    if (AppTaskMenu_IsFlashFinished(wk->yesNumber)) {
        if (AppTaskMenu_GetCursorPosition(wk->yesNumber) == 0) {
            if (!BoxSaveAccessor_GetNextFreeBoxSlot(wk->boxes, &wk->boxTray, &wk->boxPos)) {
                GameSync_ChangeState(wk, GameSync_StateNoRoom, 1599);
            } else {
                GameSync_ChangeState(wk, GameSync_StateWake, 1602);
            }
        } else {
            GameSync_ChangeState(wk, GameSync_StateEnd, 1606);
        }
        GameSyncMessage_ClearMessage(wk->msg);
        AppTaskMenu_Free(wk->yesNumber);
        reg_G2S_DB_BLDCNT = 0;
        wk->yesNumber = NULL;
    }
}

static void GameSync_StateWakeAsk(GameSyncWork *wk) {
    if (wk->seTimer % 110 == 0) {
        GFL_SoundSEPlay(SEQ_SE_SYS_26);
    }
    wk->seTimer++;
    if (GameSyncMessage_IsPrintFinished(wk->msg)) {
        wk->yesNumber = GameSyncMessage_CreateYesNumber(wk->msg, GAME_SYNC_YESNO_POSITION_UPPER);
        GameSync_ChangeState(wk, GameSync_StateWakeAnswer, 1634);
    }
}

static void GameSync_StateWakeShow(GameSyncWork *wk) {
    GameSyncMessage_ClearMessage(wk->msg);
    GameSyncDisplay_CreateActor(wk->disp, 0);
    GameSyncDisplay_CreateActor(wk->disp, 12);
    GameSyncDisplay_CreateActor(wk->disp, 6);
    GameSyncDisplay_CreateActor(wk->disp, 8);
    if (DreamWorldSave_CountItems(getDreamWorldStuffAddress(wk->save)) != 0) {
        GameSyncMessage_PrintStream(wk->msg, GameSyncMenu_Text_HaventYetReceivedItems);
    } else {
        GameSyncMessage_PrintStream(wk->msg, GameSyncMenu_Text_OkWakeUpPokemon);
    }
    GameSync_ChangeState(wk, GameSync_StateWakeAsk, 1660);
}

static void GameSync_StateWaitAccountMessage(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg)) {
        GameSync_ChangeState(wk, GameSync_StateWakeShow, 1725);
    }
}

static void GameSync_StateShowIdNext(GameSyncWork *wk) {
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
        GameSyncMessage_ClearInfo(wk->msg);
        DreamWorldSave_SetIDShown(getDreamWorldStuffAddress(wk->save), TRUE);
        wk->idShown = TRUE;
        GameSync_ChangeState(wk, GameSync_StateCheckDate, 1746);
    }
}

static void GameSync_StateShowIdWait(GameSyncWork *wk) {
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
        GameSyncMessage_LoadString(wk->msg, GameSyncMenu_Text_AccessPokemonGlobalLink);
        GameSyncMessage_PrintInfoAt(wk->msg, 7, 14);
        GameSync_ChangeState(wk, GameSync_StateShowIdNext, 1755);
    }
}

// Shows the Game Sync ID
static void GameSync_StateShowId(GameSyncWork *wk) {
    GameSyncMessage_FormatGameSyncId(wk->msg, PlayerInfo_GetProfileId(GetGameDataPlayerInfo(wk->param->gameData)));
    GameSyncMessage_PrintLoaded(wk->msg, TRUE);
    GameSyncMessage_LoadString(wk->msg, GameSyncMenu_Text_GameSyncIdHas);
    GameSyncMessage_PrintInfoAt(wk->msg, 7, 14);
    GameSync_ChangeState(wk, GameSync_StateShowIdWait, 1767);
}

static void GameSync_StateWaitCreate(GameSyncWork *wk) {
    if (GFL_NetIsInitialized()) {
        if (!GameSync_CheckHttpStatus(wk, NHttpRap_GetStatus(wk->http)) && NHttpRap_Poll(wk->http) == 0) {
            GameSyncResponse *response;

            GameSyncDisplay_DeleteActor(wk->disp, 13);
            response = NHttpRap_GetAnswer(wk->http);
            if (response->status == 2) {
                GameSync_ChangeState(wk, GameSync_StateCheckDate, 1799);
            } else if (response->status == GAME_SYNC_RESPONSE_STATUS_OK) {
                GameSyncMessage_ClearMessage(wk->msg);
                GameSync_ChangeState(wk, GameSync_StateShowId, 1803);
            } else {
                wk->error = response->status;
                GameSync_ChangeState(wk, GameSync_StateError, 1807);
            }
        }
    } else {
        GameSync_ChangeState(wk, GameSync_StateCheckDate, 1813);
    }
}

// Creates the account, sending the save data
static void GameSync_StateCreate(GameSyncWork *wk) {
    u32 size;
    void *data;

    if (GFL_NetIsInitialized()) {
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_ACCOUNT_CREATE_UPLOAD, wk->http)) {
            data = SaveControl_GetUploadData(wk->save, &size);
            NHTTPSetPostDataRaw(NHttpRap_GetConnection(wk->http), data, 0x80000);
            GameSyncDisplay_CreateActor(wk->disp, 13);
            if (NHttpRap_StartRequest(wk->http) == 0) {
                GameSync_ChangeState(wk, GameSync_StateWaitCreate, 1841);
            }
        }
    } else if (GCTX_HIDGetPressedKeys() || GFL_HIDIsTouchPressed()) {
        GameSync_ChangeState(wk, GameSync_StateWaitCreate, 1847);
    }
}

static void GameSync_StateWaitNotDreamingMessage(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        GameSync_ChangeState(wk, GameSync_StateWaitAccountMessage, 1890);
    }
}

static void GameSync_StateNotDreaming(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg)) {
        GameSyncMessage_PrintStream(wk->msg, GameSyncMenu_Text_PokemonNotDreamingYet);
        GameSync_ChangeState(wk, GameSync_StateWaitNotDreamingMessage, 1908);
    }
}

static void GameSync_StateWaitDreamingNowMessage(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        GameSync_ChangeState(wk, GameSync_StateEnd, 1921);
    }
}

static void GameSync_StateDreamingNow(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg)) {
        GameSyncMessage_PrintStream(wk->msg, GameSyncMenu_Text_PokemonDreaming);
        GameSync_ChangeState(wk, GameSync_StateWaitDreamingNowMessage, 1939);
    }
}

// Goes on by the account's state and whether this proc sends or receives
static void GameSync_HandleAccount(GameSyncWork *wk, u16 status, GameSyncResponse *response) {
    switch (response->status) {
    case GAME_SYNC_RESPONSE_STATUS_OK:
        switch (wk->param->gameSyncResult) {
        case GAME_SYNC_RESULT_NONE:
            if (status == 0) {
                GameSync_ChangeState(wk, GameSync_StateWaitAccountMessage, 1967);
            } else if (status == 3) {
                GameSync_ChangeState(wk, GameSync_StateWaitAccountMessage, 1970);
            } else if (status == GAME_SYNC_ACCOUNT_STATUS_NOT_DREAMING) {
                GameSync_ChangeState(wk, GameSync_StateNotDreaming, 1974);
            } else if (status == GAME_SYNC_ACCOUNT_STATUS_DREAMING) {
                GameSync_ChangeState(wk, GameSync_StateDreamingNow, 1978);
            } else if (status == 4) {
                GameSync_ChangeState(wk, GameSync_StateWaitAccountMessage, 1981);
            } else {
                GameSync_ChangeState(wk, GameSync_StateWaitAccountMessage, 1986);
            }
            break;
        case GAME_SYNC_RESULT_WIFI_SETTINGS:
            if (!wk->idShown) {
                GameSync_ChangeState(wk, GameSync_StateShowId, 1991);
            } else {
                GameSync_ChangeState(wk, GameSync_StateCheckDate, 1994);
            }
            break;
        }
        break;
    case 5:
        if (wk->param->gameSyncResult == GAME_SYNC_RESULT_WIFI_SETTINGS) {
            GameSync_ChangeState(wk, GameSync_StateCheckDate, 2002);
        } else {
            wk->error = response->status;
            GameSync_ChangeState(wk, GameSync_StateError, 2006);
        }
        break;
    case 8:
        switch (wk->param->gameSyncResult) {
        case GAME_SYNC_RESULT_NONE:
            GameSync_ChangeState(wk, GameSync_StateWaitAccountMessage, 2013);
            break;
        case GAME_SYNC_RESULT_WIFI_SETTINGS:
            GameSync_ChangeState(wk, GameSync_StateCreate, 2017);
            break;
        }
        break;
    default:
        wk->error = response->status;
        GameSync_ChangeState(wk, GameSync_StateError, 2023);
        break;
    }
}

static void GameSync_StateWaitAccount(GameSyncWork *wk) {
    if (GFL_NetIsInitialized()) {
        if (!GameSync_CheckHttpStatus(wk, NHttpRap_GetStatus(wk->http)) && NHttpRap_Poll(wk->http) == 0) {
            GameSyncResponse *response = NHttpRap_GetAnswer(wk->http);

            MI_CpuCopy8(&response->body.accountInfo, &wk->param->accountInfo, sizeof(GameSyncAccountInfo));
            wk->param->hasAccountInfo = TRUE;
            GameSync_HandleAccount(wk, response->body.accountInfo.status, response);
        }
    } else {
        GameSync_ChangeState(wk, GameSync_StateWaitAccountMessage, 2063);
    }
}

static void GameSync_StateRequestAccount(GameSyncWork *wk) {
    GameSyncMessage_Print(wk->msg, GameSyncMenu_Text_PleaseWaitMoment);
    GameSyncMessage_StartWaitIcon(wk->msg);
    if (GFL_NetIsInitialized()) {
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_ACCOUNT_PLAYSTATUS, wk->http) &&
            NHttpRap_StartRequest(wk->http) == 0) {
            GameSync_ChangeState(wk, GameSync_StateWaitAccount, 2085);
        }
    } else if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
        GameSync_ChangeState(wk, GameSync_StateWaitAccount, 2092);
    }
}

static void GameSync_StateWaitNoPokemonMessage(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        wk->param->gameSyncResult = GAME_SYNC_RESULT_ACCOUNT;
        GameSyncMessage_ClearMessage(wk->msg);
        GameSync_ChangeState(wk, GameSync_StateFadeOut, 2115);
    }
}

static void GameSync_StateNoPokemon(GameSyncWork *wk) {
    GameSyncMessage_PrintStream(wk->msg, GameSyncMenu_Text_ThereNoPokemonPc);
    GameSync_ChangeState(wk, GameSync_StateWaitNoPokemonMessage, 2130);
}

static void GameSync_StateWaitSpeciesFlags(GameSyncWork *wk) {
    if (GFL_NetIsInitialized()) {
        if (!GameSync_CheckHttpStatus(wk, NHttpRap_GetStatus(wk->http)) && NHttpRap_Poll(wk->http) == 0) {
            GameSyncResponse *response = NHttpRap_GetAnswer(wk->http);
            u32 status = response->status;

            if (status == GAME_SYNC_RESPONSE_STATUS_OK || status == 8) {
                MI_CpuCopy8(response->body.sendableSpecies, wk->param->sendableSpecies,
                            sizeof(wk->param->sendableSpecies));
                wk->param->gameSyncResult = GAME_SYNC_RESULT_SELECT_POKEMON;
                GameSync_ChangeState(wk, GameSync_StateFadeOut, 2162);
            } else {
                wk->error = status;
                GameSync_ChangeState(wk, GameSync_StateError, 2173);
            }
        }
    } else {
        wk->param->gameSyncResult = GAME_SYNC_RESULT_SELECT_POKEMON;
        GameSync_ChangeState(wk, GameSync_StateFadeOut, 2180);
    }
}

// Game Sync runs once a day, and not while the adventure save's countdown runs once the ID was shown
static void GameSync_StateCheckDate(GameSyncWork *wk) {
    RTCDate last;
    RTCDate today;
    u32 date;

    if (hasFullDayMinutesPassed(getSaveAdventureTimeBlock(wk->save)) && wk->idShownSaved) {
        GameSync_ChangeState(wk, GameSync_StateTooSoon, 2199);
        return;
    }
    date = DreamWorldSave_GetSyncDate(getDreamWorldStuffAddress(wk->save));
    last.year = (u8)(date >> 24);
    last.month = (u8)(date >> 16);
    last.day = (u8)(date >> 8);
    last.week = (u8)date;
    RTC_GetCachedDate(&today);
    if (RTC_GetDayOfYear(&last) == RTC_GetDayOfYear(&today)) {
        GameSync_ChangeState(wk, GameSync_StateTooSoon, 2212);
        return;
    }
    if (GFL_NetIsInitialized()) {
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_SLEEPILY_BITLIST, wk->http) &&
            NHttpRap_StartRequest(wk->http) == 0) {
            GameSync_ChangeState(wk, GameSync_StateWaitSpeciesFlags, 2220);
        }
    } else if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
        GameSync_ChangeState(wk, GameSync_StateWaitSpeciesFlags, 2227);
    }
}

static void GameSync_StateWaitSentMessage(GameSyncWork *wk) {
    if (wk->seTimer % 110 == 0) {
        GFL_SoundSEPlay(SEQ_SE_SYS_26);
    }
    wk->seTimer++;
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
        GameSync_ChangeState(wk, GameSync_StateEnd, 2249);
    }
}

static void GameSync_StateWaitSentText(GameSyncWork *wk) {
    if (GameSyncMessage_IsPrintFinished(wk->msg)) {
        GameSync_ChangeState(wk, GameSync_StateWaitSentMessage, 2267);
    }
}

static void GameSync_StateSent(GameSyncWork *wk) {
    if (wk->auxBuffer != NULL) {
        GFL_HeapFree(wk->auxBuffer);
        wk->auxBuffer = NULL;
    }
    wk->progress = 100;
    GameSyncDisplay_SetProgress(wk->disp, 100);
    GameSyncMessage_FormatPokemonNumber(wk->msg, GameSyncMenu_Text_FellAsleepItsSleeping, 0, wk->pkm);
    GameSyncMessage_PrintLoaded(wk->msg, FALSE);
    GameSyncDisplay_CreateActor(wk->disp, 8);
    GameSyncDisplay_StartFade(wk->disp, FALSE);
    GameSyncDisplay_CreateActor(wk->disp, 0);
    GameSyncDisplay_SetActorSequence(wk->disp, 4, 6);
    GameSyncDisplay_DeleteActor(wk->disp, 13);
    GFL_SoundSEPlay(SEQ_SE_SYS_25);
    GameSync_ChangeState(wk, GameSync_StateWaitSentText, 2301);
}

static void GameSync_StateWaitSendSave(GameSyncWork *wk) {
    if (wk->progress < 100) {
        wk->progress++;
    }
    GameSyncDisplay_SetProgress(wk->disp, wk->progress);
    switch (GameData_UpdateSave(wk->gameData)) {
    case SAVE_RESULT_LAST:
        if (wk->dreamWorldCopy != NULL) {
            GFL_HeapFree(wk->dreamWorldCopy);
            wk->dreamWorldCopy = NULL;
        }
        break;
    case SAVE_RESULT_NG:
        NetState_RecordError(0, 0, 0, 1011);
        NetState_SetError(0);
        break;
    case SAVE_RESULT_OK:
        wk->saving = FALSE;
        GameSync_ChangeState(wk, GameSync_StateSent, 2342);
        break;
    }
}

// Marks the Pokémon as sent and saves
static void GameSync_StateSendSave(GameSyncWork *wk) {
    DreamWorldSave *dreamWorld = getDreamWorldStuffAddress(wk->save);
    RTCDate date;

    wk->pkmTaken = FALSE;
    RTC_GetCachedDate(&date);
    DreamWorldSave_SetSyncDate(dreamWorld,
                               (date.year << 24) | ((date.month & 0xff) << 16) | ((date.day & 0xff) << 8) | date.week);
    if (DreamWorldSave_GetResultIndex(dreamWorld) != DREAM_WORLD_RESULT_INDEX_NONE) {
        DreamWorldSave_SetFlag(dreamWorld, 1);
        DreamWorldSave_SetResultIndex(dreamWorld, 126);
    }
    wk->progress = 50;
    RecordAddOne(GameData_GetRecords(wk->gameData), 119);
    JoinAvenue_RecordActivity(28);
    wk->saving = TRUE;
    GameData_StartSave(wk->gameData);
    GameSync_ChangeState(wk, GameSync_StateWaitSendSave, 2391);
}

static void GameSync_StateWaitUpload(GameSyncWork *wk) {
    getDreamWorldStuffAddress(wk->save);
    GameSyncDisplay_UpdateFloats(wk->disp);
    if (GameSync_IsNewAccount(wk)) {
        if (wk->frames == 0) {
            GameSyncMessage_LoadString(wk->msg, GameSyncMenu_Text_CanLetPokemonPlay);
            GameSyncMessage_PrintInfo(wk->msg);
        } else if (wk->frames == 360) {
            GameSyncMessage_LoadString(wk->msg, GameSyncMenu_Text_MustSetUpGame);
            GameSyncMessage_PrintInfo(wk->msg);
        } else if (wk->frames == 720) {
            GameSyncMessage_LoadString(wk->msg, GameSyncMenu_Text_PleaseReadInstructionBooklet);
            GameSyncMessage_PrintInfo(wk->msg);
        }
        wk->frames++;
    }
    if (GameSync_IsOnline(wk)) {
        if (wk->progress < 50) {
            wk->progress++;
        }
        GameSyncDisplay_SetProgress(wk->disp, wk->progress);
        if (!GameSync_CheckHttpStatus(wk, NHttpRap_GetStatus(wk->http)) && NHttpRap_Poll(wk->http) == 0) {
            GameSyncResponse *response = NHttpRap_GetAnswer(wk->http);

            if (GameSync_IsNewAccount(wk)) {
                GameSyncMessage_ClearInfo(wk->msg);
            }
            if (response->status == GAME_SYNC_RESPONSE_STATUS_OK) {
                GameSync_ChangeState(wk, GameSync_StateSendSave, 2456);
                return;
            }
            wk->error = response->status;
            GameSync_ChangeState(wk, GameSync_StateError, 2460);
        }
        return;
    }
    GameSyncDisplay_SetProgress(wk->disp, wk->idleProgress);
    if (++wk->idleProgress == 100) {
        if (GameSync_IsNewAccount(wk)) {
            GameSyncMessage_ClearInfo(wk->msg);
        }
        GameSync_ChangeState(wk, GameSync_StateSendSave, 2474);
    }
}

static void GameSync_StateUpload(GameSyncWork *wk) {
    u32 size;

    getDreamWorldStuffAddress(wk->save);
    if (GameSyncMessage_IsPrintFinished(wk->msg)) {
        wk->frames = 0;
        if (GameSync_IsOnline(wk)) {
            if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_SAVEDATA_UPLOAD, wk->http)) {
                void *data = SaveControl_GetUploadData(wk->save, &size);

                NHTTPSetPostDataRaw(NHttpRap_GetConnection(wk->http), data, 0x80000);
                GameSyncDisplay_SetProgress(wk->disp, 0);
                wk->progress = 0;
                if (NHttpRap_StartRequest(wk->http) == 0) {
                    GameSync_ChangeState(wk, GameSync_StateWaitUpload, 2505);
                }
            }
        } else {
            GameSyncDisplay_SetProgress(wk->disp, 0);
            GameSync_ChangeState(wk, GameSync_StateWaitUpload, 2511);
        }
    }
}

static void GameSync_StateSendAnimText(GameSyncWork *wk) {
    if (--wk->timer == 0) {
        GameSyncDisplay_StartWave(wk->disp);
        GameSyncMessage_PrintStream(wk->msg, GameSyncMenu_Text_PokemonHasBeenTucked);
        GameSyncMessage_StartWaitIcon(wk->msg);
        GameSyncDisplay_StartFade(wk->disp, TRUE);
        GameSyncDisplay_SetActorSequence(wk->disp, 4, 5);
        GameSyncDisplay_SetActorSequence(wk->disp, 0, 0);
        GameSyncDisplay_CreateActor(wk->disp, 12);
        GameSyncDisplay_CreateActor(wk->disp, 13);
        GFL_SoundSEPlay(SEQ_SE_SYS_24);
        GameSync_ChangeState(wk, GameSync_StateUpload, 2543);
    }
}

static void GameSync_StateSendAnimLeave(GameSyncWork *wk) {
    if (--wk->timer == 0) {
        GameSyncDisplay_CreateActor(wk->disp, 4);
        wk->timer = 60;
        GameSync_ChangeState(wk, GameSync_StateSendAnimText, 2560);
    }
}

static void GameSync_StateSendAnimJump(GameSyncWork *wk) {
    if (--wk->timer == 0) {
        GameSyncDisplay_SetActorSequence(wk->disp, 0, 1);
        GameSyncDisplay_CreateActor(wk->disp, 2);
        GameSyncDisplay_CreateActor(wk->disp, 3);
        wk->timer = 15;
        GameSync_ChangeState(wk, GameSync_StateSendAnimLeave, 2582);
    }
}

static void GameSync_StateSendAnimIcon(GameSyncWork *wk) {
    if (--wk->timer == 0) {
        GameSyncDisplay_CreateSubActor(wk->disp);
        GameSyncDisplay_StartPokemonIcon(wk->disp);
        wk->timer = 70;
        GameSync_ChangeState(wk, GameSync_StateSendAnimJump, 2603);
    }
}

static void GameSync_StateSendShowIcon(GameSyncWork *wk) {
    GameSyncDisplay_CreatePokemonIcon(wk->disp, PokemonParty_GetBoxPkm(wk->pkm), CELL_ACTOR_SURFACE_SUB);
    wk->timer = 10;
    GameSync_ChangeState(wk, GameSync_StateSendAnimIcon, 2621);
}

// Takes the Pokémon chosen out of its box into the Dream World save
static void GameSync_StateSend(GameSyncWork *wk) {
    DreamWorldSave *dreamWorld = getDreamWorldStuffAddress(wk->save);
    BoxPkm *boxPkm;

    if (wk->pkm != NULL) {
        GFL_HeapFree(wk->pkm);
        wk->pkm = NULL;
    }
    boxPkm = BoxSaveAccessor_GetPkm(wk->boxes, wk->boxTray, wk->boxPos);
    if (boxPkm != NULL) {
        PartyPkm *pkm = boxPkmRegenToPartyPkm(boxPkm, wk->heapId);

        DreamWorldSave_SetPkm(dreamWorld, pkm);
        wk->pkm = pkm;
        BoxSaveAccessor_ClearPkm(wk->boxes, wk->boxTray, wk->boxPos);
        DreamWorldSave_SetPokemonAsleep(dreamWorld, TRUE);
        wk->pkmTaken = TRUE;
    }
    GameSyncDisplay_CreateActor(wk->disp, 0);
    GameSyncDisplay_CreateActor(wk->disp, 12);
    GameSync_ChangeState(wk, GameSync_StateSendShowIcon, 2673);
}

static void GameSync_OnDwcError(void *work, int code, int errorType, int error) {
    GameSyncWork *wk = work;

    if (wk->http != NULL) {
        NHttpRap_EndRequest(wk->http);
        NHttpRap_Destroy(wk->http);
        wk->http = NULL;
    }
}

// Undoes what Game Sync changed in the Dream World save, after an error
static void GameSync_RestoreDreamWorld(GameSyncWork *wk) {
    DreamWorldSave *dreamWorld = getDreamWorldStuffAddress(wk->save);

    if (wk->dreamWorldCopy != NULL) {
        MI_CpuCopy8(wk->dreamWorldCopy, dreamWorld, DreamWorldSave_GetSize());
        GFL_HeapFree(wk->dreamWorldCopy);
        wk->dreamWorldCopy = NULL;
    }
    if (wk->pkmTaken) {
        PartyPkm *pkm = DreamWorldSave_GetPkm(dreamWorld);

        BoxSaveAccessor_SetPkm(wk->boxes, wk->boxTray, wk->boxPos, PokemonParty_ToBoxPkm(pkm));
        PokemonParty_ClearPkm(pkm);
        DreamWorldSave_SetPokemonAsleep(dreamWorld, FALSE);
        wk->pkmTaken = FALSE;
    }
}

static BOOL GameSync_PersonExists(GameSyncResultPerson *person) {
    if (person->profileId != 0) {
        return TRUE;
    }
    return FALSE;
}

static void GameSync_PersonToPlayerInfo(GameSyncResultPerson *person, PlayerInfo *info) {
    int offset = 0;
    u16 style;

    MI_CpuFill8(info, 0, 0x20);
    copyTrainerName(info, person->name);
    PlayerInfo_InitProfileId(info, person->profileId);
    PlayerInfo_SetCountryAndProvince(info, person->country, person->province);
    setTrainerGender(info, person->gender);
    setIDAsUInt(info, person->id);
    PlayerInfo_SetVersion(info, person->gameVersion);
    PlayerInfo_SetRegion(info, person->language);
    // The Union Room look: the ID picks one of 8, and girls have the other 8
    style = person->id & 7;
    if (person->gender) {
        offset = 8;
    }
    style = style + (u16)offset;
    PlayerInfo_SetUnionView(info, style);
}

static void GameSync_AddJoinAvenuePeople(GameData *gameData, GameSyncResultPerson *people, HeapID heapId) {
    JoinAvenueSave *joinAvenue = SaveControl_GetJoinAvenue(GameData_GetSaveControl(gameData));
    JoinAvenueEntry *entry = JoinAvenueEntry_Create(heapId);
    PlayerInfo *info = PlayerInfo_Create(heapId);
    int i;

    for (i = 0; i < 12; i++) {
        GameSyncResultPerson *person = &people[i];

        if (GameSync_PersonExists(person)) {
            GameSync_PersonToPlayerInfo(person, info);
            JoinAvenueEntry_Init(entry, info, person->species, 7);
            JoinAvenue_Add(joinAvenue, gameData, entry, 2);
        }
    }
    GFL_HeapFree(info);
    JoinAvenueEntry_Free(entry);
}

static BOOL GameSync_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    EventGameSync *pParent = param;
    GameSyncWork *wk;
    s32 profileID;

    GFL_OvlLoad(OVERLAY_ID(189));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_GAME_SYNC, 0x88000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(GameSyncWork), HEAPID_GAME_SYNC);
    MI_CpuFill8(wk, 0, sizeof(GameSyncWork));
    wk->heapId = HEAPID_GAME_SYNC;
    GFL_ASSERT(pParent);
    if (pParent != NULL) {
        wk->param = pParent;
        wk->gameData = pParent->gameData;
        wk->save = GameData_GetSaveControl(pParent->gameData);
        profileID = PlayerInfo_GetProfileId(GetGameDataPlayerInfo(pParent->gameData));
        wk->boxes = GameData_GetBoxSaveAccessor(pParent->gameData);
        wk->boxTray = pParent->boxTray;
        wk->boxPos = pParent->boxPosition;
        wk->idShownSaved = DreamWorldSave_GetIDShown(getDreamWorldStuffAddress(wk->save));
        wk->idShown = wk->idShownSaved;
        getDreamWorldStuffAddress(wk->save);
        switch (pParent->gameSyncResult) {
        case GAME_SYNC_RESULT_NONE:
            GFL_ASSERT(profileID);
            GameSync_ChangeState(wk, GameSync_StateRequestAccount, 2869);
            break;
        case GAME_SYNC_RESULT_ACCOUNT:
            GFL_ASSERT(profileID);
            GameSync_ChangeState(wk, GameSync_StateSend, 2873);
            break;
        case GAME_SYNC_RESULT_CONNECT:
            GFL_ASSERT(profileID);
            GameSync_ChangeState(wk, GameSync_StateSend, 2877);
            break;
        case GAME_SYNC_RESULT_WIFI_SETTINGS:
            GFL_ASSERT(profileID);
            GameSync_ChangeState(wk, GameSync_StateRequestAccount, 2881);
            break;
        case GAME_SYNC_RESULT_NO_POKEMON:
            GameSync_ChangeState(wk, GameSync_StateNoPokemon, 2884);
            break;
        }
        if (pParent->gameSyncResult != GAME_SYNC_RESULT_NO_POKEMON) {
            wk->http = NHttpRap_Create(HEAPID_GAME_SYNC, profileID, pParent->loginBuffer);
            DWCRap_SetErrorFunc(GameSync_OnDwcError, wk);
        }
    }
    wk->disp = GameSyncDisplay_Create(wk->heapId);
    wk->msg = GameSyncMessage_Create(wk->heapId, TEXT_BANK_GAME_SYNC_MENU);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, wk->heapId);
    GFL_NetSetIconScreen(FALSE, wk->heapId);
    return TRUE;
}

static BOOL GameSync_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    GameSyncWork *wk = work;
    GameSyncStateFunction func = wk->state;
    BOOL done = TRUE;

    if (GFL_WipeIsFinished() && !wk->busy && GFL_NetErrCheck()) {
        if (wk->download != NULL) {
            GameSyncDownload_Cleanup(wk->download);
        }
        NHttpRap_EndRequest(wk->http);
        if (wk->saving) {
            GameData_CancelSave(wk->gameData);
            wk->saving = FALSE;
        }
        GameSync_RestoreDreamWorld(wk);
        if (wk->receiving) {
            GFL_NetErrShowWifi(41);
        }
        Wipe_SetScreenCovered(0, WIPE_COLOR_BLACK);
        Wipe_SetScreenCovered(1, WIPE_COLOR_BLACK);
        DWCRapCommon_CheckError(1, 0);
        wk->param->gameSyncResult = GAME_SYNC_RESULT_RETRY_LOGIN;
        return TRUE;
    }
    if (func != NULL) {
        func(wk);
        done = FALSE;
    }
    if (wk->yesNumber != NULL) {
        AppTaskMenu_Update(wk->yesNumber);
    }
    if (wk->download != NULL) {
        GameSyncDownload_Main(wk->download);
    }
    GameSyncDisplay_Main(wk->disp);
    GameSyncMessage_Main(wk->msg);
    return done;
}

static BOOL GameSync_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    GameSyncWork *wk = work;

    if (!GFL_WipeIsFinished()) {
        return FALSE;
    }
    if (wk->yesNumber != NULL) {
        AppTaskMenu_Free(wk->yesNumber);
    }
    if (wk->result != NULL) {
        GFL_HeapFree(wk->result);
        wk->result = NULL;
    }
    GameSyncMessage_Free(wk->msg);
    GameSyncDisplay_Free(wk->disp);
    GameSyncDownload_Free(wk->download);
    if (wk->musical != NULL) {
        GFL_HeapFree(wk->musical);
    }
    if (wk->pokedexSkin != NULL) {
        GFL_HeapFree(wk->pokedexSkin);
    }
    if (wk->cgearSkin != NULL) {
        GFL_HeapFree(wk->cgearSkin);
    }
    if (wk->pkm != NULL) {
        GFL_HeapFree(wk->pkm);
    }
    if (wk->auxBuffer != NULL) {
        GFL_HeapFree(wk->auxBuffer);
    }
    if (GFL_NetIsInitialized()) {
        DWCRap_SetEventFunc(NULL, NULL);
    }
    if (wk->http != NULL) {
        NHttpRap_Destroy(wk->http);
        DWCRap_SetErrorFunc(NULL, NULL);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_GAME_SYNC);
    GFL_OvlUnload(OVERLAY_ID(189));
    return TRUE;
}
