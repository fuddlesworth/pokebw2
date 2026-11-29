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
typedef void (*GameSyncStateFunction)(GameSyncWork *work);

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
    GameSyncDownload *download;
    PartyPkm *pkm;
    NHttpRap *http;
    GameSyncDisplay *disp;
    GameSyncMessage *msg;
    AppTaskMenu *yesNumber;
    EventGameSync *param;
    BoxSaveAccessor *boxes;
    SaveControl *save;
    GameData *gameData;
    MusicalDistributionWork *musical;
    void *dreamWorldCopy;
    GameSyncResult *result;
    void *pokedexSkin;
    void *cgearSkin;
    void *auxBuffer;
    int boxTray;
    int boxPosition;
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

static BOOL GameSync_CheckHttpStatus(GameSyncWork *work, int status);
static BOOL GameSync_IsOnline(GameSyncWork *work);
static BOOL GameSync_IsNewAccount(GameSyncWork *work);
static BOOL GameSync_HasAccountPokemon(GameSyncWork *work);
static void GameSync_SetState(GameSyncWork *work, GameSyncStateFunction state);
static void GameSync_ChangeState(GameSyncWork *work, GameSyncStateFunction state, int line);
static void GameSync_StateWaitFadeOut(GameSyncWork *work);
static void GameSync_StateFadeOut(GameSyncWork *work);
static void GameSync_StateWaitCleanup(GameSyncWork *work);
static void GameSync_StateErrorWait(GameSyncWork *work);
static void GameSync_StateError(GameSyncWork *work);
static void GameSync_StateEnd(GameSyncWork *work);
static void GameSync_StateWaitDownloadsShown(GameSyncWork *work);
static void GameSync_StateShowDownloads(GameSyncWork *work);
static void GameSync_StateWaitLevelUp(GameSyncWork *work);
static void GameSync_StateWaitReceived(GameSyncWork *work);
static void GameSync_OnPokemonAnimEnd(u32 param, fx32 frame);
static void GameSync_ReceivePokemon(GameSyncWork *work);
static void GameSync_StateWaitReceiveSave(GameSyncWork *work);
static void GameSync_StateWaitFinishDownload(GameSyncWork *work);
static void GameSync_StateFinishDownload(GameSyncWork *work);
static void GameSync_StateWaitReceiveSaveStart(GameSyncWork *work);
static void GameSync_StateReceive(GameSyncWork *work);
static void GameSync_StateCleanupDownload(GameSyncWork *work);
static void GameSync_StateCGearSaved(GameSyncWork *work);
static void GameSync_StateWaitCGearSave(GameSyncWork *work);
static void GameSync_StateCGearDownloaded(GameSyncWork *work);
static void GameSync_StatePokedexSaved(GameSyncWork *work);
static void GameSync_StateWaitPokedexSave(GameSyncWork *work);
static void GameSync_StatePokedexDownloaded(GameSyncWork *work);
static void GameSync_StateWaitMusicalImport(GameSyncWork *work);
static void GameSync_MusicalDownloaded(GameSyncWork *work, int size);
static void GameSync_StateWaitDownloadCleanup(GameSyncWork *work);
static void GameSync_StateDownloaded(GameSyncWork *work);
static void GameSync_StateWaitFile(GameSyncWork *work);
static void GameSync_StateGetFile(GameSyncWork *work);
static void GameSync_StateWaitFileList(GameSyncWork *work);
static void GameSync_StateGetFileList(GameSyncWork *work);
static void GameSync_StateSetAttribute(GameSyncWork *work);
static void GameSync_StateStartDownload(GameSyncWork *work);
static void GameSync_StateNextDownload(GameSyncWork *work);
static void GameSync_SetEntries(DreamWorldSave *dreamWorld, GameSyncResult *result);
static BOOL GameSync_SetItems(DreamWorldSave *dreamWorld, GameSyncResult *result);
static BOOL GameSync_HasItems(DreamWorldSave *dreamWorld, GameSyncResult *result);
static void GameSync_AddForestPokemon(GameSyncWork *work, DreamWorldSave *dreamWorld, int species, int sex, int form,
                                      int move, int actorType);
static void GameSync_AddForestPokemonList(GameSyncWork *work, DreamWorldSave *dreamWorld, GameSyncResult *result);
static void GameSync_SetFloatItems(GameSyncWork *work, GameSyncResult *result);
static void GameSync_ReadResult(GameSyncWork *work, DreamWorldSave *dreamWorld, GameSyncResult *result,
                                GameSyncResponse *response);
static BOOL GameSync_AreAccountItemsUnique(GameSyncWork *work);
static void GameSync_StateWaitResult(GameSyncWork *work);
static void GameSync_StateRequestResult(GameSyncWork *work);
static void GameSync_StateWaitWakeMessage(GameSyncWork *work);
static void GameSync_StateWake(GameSyncWork *work);
static void GameSync_StateWaitTooSoon(GameSyncWork *work);
static void GameSync_StateTooSoon(GameSyncWork *work);
static void GameSync_StateWaitNoRoomMessage(GameSyncWork *work);
static void GameSync_StateNoRoom(GameSyncWork *work);
static void GameSync_StateWakeAnswer(GameSyncWork *work);
static void GameSync_StateWakeAsk(GameSyncWork *work);
static void GameSync_StateWakeShow(GameSyncWork *work);
static void GameSync_StateWaitAccountMessage(GameSyncWork *work);
static void GameSync_StateShowIdNext(GameSyncWork *work);
static void GameSync_StateShowIdWait(GameSyncWork *work);
static void GameSync_StateShowId(GameSyncWork *work);
static void GameSync_StateWaitCreate(GameSyncWork *work);
static void GameSync_StateCreate(GameSyncWork *work);
static void GameSync_StateWaitNotDreamingMessage(GameSyncWork *work);
static void GameSync_StateNotDreaming(GameSyncWork *work);
static void GameSync_StateWaitDreamingNowMessage(GameSyncWork *work);
static void GameSync_StateDreamingNow(GameSyncWork *work);
static void GameSync_HandleAccount(GameSyncWork *work, u16 status, GameSyncResponse *response);
static void GameSync_StateWaitAccount(GameSyncWork *work);
static void GameSync_StateRequestAccount(GameSyncWork *work);
static void GameSync_StateWaitNoPokemonMessage(GameSyncWork *work);
static void GameSync_StateNoPokemon(GameSyncWork *work);
static void GameSync_StateWaitSpeciesFlags(GameSyncWork *work);
static void GameSync_StateCheckDate(GameSyncWork *work);
static void GameSync_StateWaitSentMessage(GameSyncWork *work);
static void GameSync_StateWaitSentText(GameSyncWork *work);
static void GameSync_StateSent(GameSyncWork *work);
static void GameSync_StateWaitSendSave(GameSyncWork *work);
static void GameSync_StateSendSave(GameSyncWork *work);
static void GameSync_StateWaitUpload(GameSyncWork *work);
static void GameSync_StateUpload(GameSyncWork *work);
static void GameSync_StateSendAnimText(GameSyncWork *work);
static void GameSync_StateSendAnimLeave(GameSyncWork *work);
static void GameSync_StateSendAnimJump(GameSyncWork *work);
static void GameSync_StateSendAnimIcon(GameSyncWork *work);
static void GameSync_StateSendShowIcon(GameSyncWork *work);
static void GameSync_StateSend(GameSyncWork *work);
static void GameSync_OnDwcError(void *work, int code, int errorType, int error);
static void GameSync_RestoreDreamWorld(GameSyncWork *work);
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
static BOOL GameSync_CheckHttpStatus(GameSyncWork *work, int status) {
    switch (status) {
    case GAME_SYNC_HTTP_STATUS_SERVICE_UNAVAILABLE:
        work->error = GAME_SYNC_ERROR_SERVICE_UNAVAILABLE;
        GameSync_ChangeState(work, GameSync_StateError, 218);
        return TRUE;
    case GAME_SYNC_HTTP_STATUS_BAD_GATEWAY:
        work->error = GAME_SYNC_ERROR_BAD_GATEWAY;
        GameSync_ChangeState(work, GameSync_StateError, 222);
        return TRUE;
    default:
        if (status >= 400) {
            work->error = GAME_SYNC_ERROR_HTTP;
            GameSync_ChangeState(work, GameSync_StateError, 228);
            return TRUE;
        }
        return FALSE;
    }
}

static BOOL GameSync_IsOnline(GameSyncWork *work) {
    EventGameSync *param = work->param;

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

static BOOL GameSync_IsNewAccount(GameSyncWork *work) {
    EventGameSync *param = work->param;

    if (param->hasAccountInfo && param->accountInfo.status == 0) {
        return TRUE;
    }
    return FALSE;
}

static BOOL GameSync_HasAccountPokemon(GameSyncWork *work) {
    EventGameSync *param = work->param;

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

static void GameSync_SetState(GameSyncWork *work, GameSyncStateFunction state) {
    work->state = state;
}

// Changes the state, from a line that the debug build reported
static void GameSync_ChangeState(GameSyncWork *work, GameSyncStateFunction state, int line) {
    GameSync_SetState(work, state);
}

static void GameSync_StateWaitFadeOut(GameSyncWork *work) {
    if (GFL_WipeIsFinished()) {
        GameSync_ChangeState(work, NULL, 350);
    }
}

static void GameSync_StateFadeOut(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, work->heapId);
        GameSync_ChangeState(work, GameSync_StateWaitFadeOut, 370);
    }
}

static void GameSync_StateWaitCleanup(GameSyncWork *work) {
    if (GameSyncDownload_IsSucceeded(work->download)) {
        GameSyncDownload_Free(work->download);
        work->download = NULL;
        GameSync_ChangeState(work, GameSync_StateEnd, 387);
    }
}

static void GameSync_StateErrorWait(GameSyncWork *work) {
    if (!work->receiving && ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        if (work->saving) {
            GameData_CancelSave(work->gameData);
            work->saving = FALSE;
        }
        GameSync_RestoreDreamWorld(work);
        if (work->download != NULL) {
            // BUG: the end replaces the wait for the download's cleanup, so the proc's exit frees the download without
            // waiting for it
#ifdef BUGFIX
            if (GameSyncDownload_Cleanup(work->download)) {
                GameSync_ChangeState(work, GameSync_StateWaitCleanup, 408);
            } else {
                GameSync_ChangeState(work, GameSync_StateEnd, 410);
            }
#else
            if (GameSyncDownload_Cleanup(work->download)) {
                GameSync_ChangeState(work, GameSync_StateWaitCleanup, 408);
            }
            GameSync_ChangeState(work, GameSync_StateEnd, 410);
#endif
        } else {
            GameSync_ChangeState(work, GameSync_StateEnd, 413);
        }
    }
}

static void GameSync_StateError(GameSyncWork *work) {
    int messageId = work->error + 29;

    if (work->http != NULL) {
        NHttpRap_EndRequest(work->http);
    }
    if (work->error == GAME_SYNC_ERROR_DOWNLOAD) {
        messageId = GameSyncMenu_Text_ErrorOccurredServerPlease_5;
    } else if (work->error == GAME_SYNC_ERROR_SERVICE_UNAVAILABLE) {
        messageId = GameSyncMenu_Text_ServerExperiencingHighTraffic;
    } else if (work->error == GAME_SYNC_ERROR_BAD_GATEWAY) {
        messageId = GameSyncMenu_Text_ServerUndergoingMaintenanceCan;
    } else if (work->error == GAME_SYNC_ERROR_HTTP) {
        messageId = GameSyncMenu_Text_CommunicationErrorOccurredPlease_4;
    } else if (work->error == 10) {
        messageId = GameSyncMenu_Text_CommunicationErrorOccurredPlease_4;
    } else if (work->error <= 0 || work->error >= 11) {
        messageId = GameSyncMenu_Text_CommunicationErrorOccurredPlease_4;
    }
    GameSyncMessage_ClearMessage(work->msg);
    GameSyncDisplay_DeleteActor(work->disp, 13);
    GameSyncMessage_LoadString(work->msg, messageId);
    GameSyncMessage_PrintInfoAt(work->msg, 1, 16);
    GameSync_ChangeState(work, GameSync_StateErrorWait, 457);
}

static void GameSync_StateEnd(GameSyncWork *work) {
    work->param->gameSyncResult = GAME_SYNC_RESULT_DONE;
    GameSync_ChangeState(work, GameSync_StateFadeOut, 473);
}

static void GameSync_StateWaitDownloadsShown(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        GameSync_ChangeState(work, GameSync_StateEnd, 489);
    }
}

// Shows what was downloaded: the C-Gear skin, the musical and the Pokédex skin
static void GameSync_StateShowDownloads(GameSyncWork *work) {
    u32 messageIds[] = { GameSyncMenu_Text_GameSync,
                         GameSyncMenu_Text_CGearSkinHas_2,
                         GameSyncMenu_Text_MusicalShowHasChanged,
                         GameSyncMenu_Text_CGearSkinHas_3,
                         GameSyncMenu_Text_PokedexSkinHasChanged,
                         GameSyncMenu_Text_CGearSkinHas_4,
                         GameSyncMenu_Text_MusicalShowHasChanged_2,
                         GameSyncMenu_Text_CGearSkinHas };

    if (work->downloadFlags) {
        GameSyncMessage_ClearMessage(work->msg);
        GameSyncMessage_LoadString(work->msg, messageIds[work->downloadFlags]);
        GameSyncMessage_PrintInfoAt(work->msg, 1, 8);
        GameSync_ChangeState(work, GameSync_StateWaitDownloadsShown, 512);
    } else {
        GameSync_ChangeState(work, GameSync_StateEnd, 515);
    }
}

static void GameSync_StateWaitLevelUp(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg)) {
        work->wait--;
        if (work->wait <= 0) {
            if (work->wait == 0) {
                GFL_SoundBGMPop();
                GFL_SoundBGMSetPaused(FALSE);
                GFL_SoundBGMFadeIn(6);
            }
            if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
                GameSync_ChangeState(work, GameSync_StateShowDownloads, 539);
            }
        }
    }
}

static void GameSync_StateWaitReceived(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        if (work->levels == 0) {
            GameSync_ChangeState(work, GameSync_StateShowDownloads, 551);
            return;
        }
        GameSyncMessage_ClearInfo(work->msg);
        GameSyncMessage_FormatPokemonNumber(work->msg, GameSyncMenu_Text_HasGainedLevelS, work->levels, work->pkm);
        GameSyncMessage_PrintLoaded(work->msg, FALSE);
        GFL_SoundBGMSetPaused(TRUE);
        GFL_SoundBGMPush();
        GFL_SoundBGMPlay(SEQ_ME_LVUP, SND_CHANNEL_MASK_ALL);
        work->wait = 180;
        GameSync_ChangeState(work, GameSync_StateWaitLevelUp, 562);
    }
}

static void GameSync_OnPokemonAnimEnd(u32 param, fx32 frame) {
    GameSyncWork *work = (GameSyncWork *)param;

    GameSyncDisplay_SetActorSequence(work->disp, 0, 0);
    GameSyncDisplay_CreateActor(work->disp, 12);
    GameSyncDisplay_PokemonIconSequence2(work->disp);
}

// Takes the Pokémon back from the Dream World into the first free box slot, with the levels it gained
static void GameSync_ReceivePokemon(GameSyncWork *work) {
    DreamWorldSave *dreamWorld = getDreamWorldStuffAddress(work->save);

    if (work->pkm != NULL) {
        GFL_HeapFree(work->pkm);
        work->pkm = NULL;
    }
    if (BoxSaveAccessor_GetNextFreeBoxSlot(work->boxes, &work->boxTray, &work->boxPosition)) {
        PartyPkm *pkm = GFL_HeapAllocate(work->heapId, PokemonParty_GetPkmRawSize(), TRUE, "gsync_state.c", 597);
        u32 size = PokemonParty_GetPkmRawSize();

        MI_CpuCopy8(DreamWorldSave_GetPkm(dreamWorld), pkm, size);
        if (work->levels != 0) {
            int level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);

            if (level == 100) {
                work->levels = 0;
            }
            if (level + work->levels > 100) {
                work->levels = 100 - level;
                level = 100;
            } else {
                level = level + work->levels;
            }
            setLevel(pkm, level);
        }
        BoxSaveAccessor_InsertPkm(work->boxes, PokemonParty_ToBoxPkm(pkm));
        work->pkm = pkm;
        DreamWorldSave_SetPokemonAsleep(dreamWorld, FALSE);
        DreamWorldSave_SetLastResultID(dreamWorld, work->resultId);
        MedalBox_GiveMedal(SaveControl_GetMedalBox(work->save), 232);
    }
}

static void GameSync_StateWaitReceiveSave(GameSyncWork *work) {
    CellActorCallback callback;

    getDreamWorldStuffAddress(work->save);
    if (GameData_UpdateSave(work->gameData) == SAVE_RESULT_OK) {
        work->saving = FALSE;
        work->receiving = FALSE;
        work->busy = FALSE;
        JoinAvenue_RecordActivity(28);
        GameSyncMessage_ClearMessage(work->msg);
        GameSyncMessage_FormatPokemonNumber(work->msg, GameSyncMenu_Text_HasWokenUp_2, 0, work->pkm);
        GameSyncMessage_PrintInfoAt(work->msg, 1, 4);
        GameSyncDisplay_CreateActor(work->disp, 0);
        GameSyncDisplay_SetActorSequence(work->disp, 6, 7);
        GameSyncDisplay_SetActorSequence(work->disp, 0, 1);
        GameSyncDisplay_DeleteActor(work->disp, 13);
        callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
        callback.param = (u32)work;
        callback.func = GameSync_OnPokemonAnimEnd;
        GameSyncDisplay_SetActorCallback(work->disp, 0, &callback);
        GameSyncDisplay_StartFade(work->disp, FALSE);
        GameSyncDisplay_CreatePokemonIcon(work->disp, PokemonParty_GetBoxPkm(work->pkm), CELL_ACTOR_SURFACE_MAIN);
        GameSyncDisplay_PokemonIconSequence1(work->disp);
        GFL_SoundSEPlay(SEQ_SE_SYS_25);
        GameSync_ChangeState(work, GameSync_StateWaitReceived, 686);
    }
}

static void GameSync_StateWaitFinishDownload(GameSyncWork *work) {
    int status = NHttpRap_GetStatus(work->http);

    if (!GameSync_CheckHttpStatus(work, status) && NHttpRap_Poll(work->http) == 0) {
        NHttpRap_GetAnswer(work->http);
        getDreamWorldStuffAddress(work->save);
        work->busy = TRUE;
        GameSync_ChangeState(work, GameSync_StateWaitReceiveSave, 711);
    }
}

static void GameSync_StateFinishDownload(GameSyncWork *work) {
    if (work->wait != 0) {
        work->wait--;
        return;
    }
    if (GFL_NetIsInitialized() && NHttpRap_SendRequest(NHTTP_RAP_REQUEST_SAVEDATA_DOWNLOAD_FINISH, work->http)) {
        work->request[0] = 1;
        work->request[1] = 0;
        NHTTPSetPostDataRaw(NHttpRap_GetConnection(work->http), work->request, sizeof(work->request));
        if (NHttpRap_StartRequest(work->http) == 0) {
            GameSync_ChangeState(work, GameSync_StateWaitFinishDownload, 743);
        }
    }
}

static void GameSync_StateWaitReceiveSaveStart(GameSyncWork *work) {
    if (work->progress < 100) {
        work->progress++;
    }
    GameSyncDisplay_SetProgress(work->disp, work->progress);
    if (GameData_UpdateSave(work->gameData) == SAVE_RESULT_LAST) {
        work->wait = GFL_RandomLC(190);
        GameSync_ChangeState(work, GameSync_StateFinishDownload, 768);
    }
}

// Takes the Pokémon back and stores what it brought, then saves
static void GameSync_StateReceive(GameSyncWork *work) {
    DreamWorldSave *dreamWorld = getDreamWorldStuffAddress(work->save);

    work->receiving = TRUE;
    GameSync_ReceivePokemon(work);
    if (!GameSync_HasAccountPokemon(work)) {
        GameSync_SetItems(dreamWorld, work->result);
        GameSync_AddForestPokemonList(work, dreamWorld, work->result);
        GameSync_SetEntries(dreamWorld, work->result);
        DreamWorldSave_SetMode(dreamWorld, work->result->dreamWorldMode);
        GameSync_AddJoinAvenuePeople(work->gameData, work->result->people, work->heapId);
    } else {
        int i;
        GameSyncAccountInfo *info = &work->param->accountInfo;

        GameSync_AddForestPokemon(work, dreamWorld, info->species, info->sex, info->form, info->move, GFL_RandomLC(8));
        for (i = 0; i < 20; i++) {
            DreamWorldSave_SetItem(dreamWorld, i, info->items[i], info->itemCounts[i]);
        }
    }
    work->saving = TRUE;
    GameData_StartSave(work->gameData);
    GameSync_ChangeState(work, GameSync_StateWaitReceiveSaveStart, 814);
}

static void GameSync_StateCleanupDownload(GameSyncWork *work) {
    if (GameSyncDownload_Cleanup(work->download)) {
        GameSync_ChangeState(work, GameSync_StateWaitDownloadCleanup, 822);
        return;
    }
    work->error = GAME_SYNC_ERROR_DOWNLOAD;
    GameSync_ChangeState(work, GameSync_StateError, 826);
}

static void GameSync_StateCGearSaved(GameSyncWork *work) {
    work->getCGear = FALSE;
    GFL_HeapFree(work->cgearSkin);
    work->busy = FALSE;
    work->cgearSkin = NULL;
    GameSync_ChangeState(work, GameSync_StateCleanupDownload, 837);
}

static void GameSync_StateWaitCGearSave(GameSyncWork *work) {
    SaveControl *save = GameData_GetSaveControl(work->gameData);

    if (GameData_UpdateSaveBlock(work->gameData, SAVE_EXTRA_ID_CGEAR_PICTURE) == SAVE_RESULT_OK) {
        freeIntermediateSaveExtraBlksAfterLoad2(save, SAVE_EXTRA_ID_CGEAR_PICTURE);
        CGearSettings_SetSkinValid(CGearSettings_GetFromSave(save), TRUE);
        GameSync_ChangeState(work, GameSync_StateCGearSaved, 848);
    }
}

static void GameSync_StateCGearDownloaded(GameSyncWork *work) {
    SaveControl *save = GameData_GetSaveControl(work->gameData);
    u8 *buffer = GameSyncDownload_GetBuffer(work->download);
    u16 crc = getCRC16(buffer, GAME_SYNC_CGEAR_SKIN_SIZE);
    u8 *skin;

    if (crc != *(u16 *)(buffer + GAME_SYNC_CGEAR_SKIN_SIZE)) {
        work->error = GAME_SYNC_ERROR_DOWNLOAD;
        GameSync_ChangeState(work, GameSync_StateError, 866);
        return;
    }
    work->busy = TRUE;
    skin = GFL_HeapAllocate(work->heapId, 0x2800, FALSE, "gsync_state.c", 871);
    work->cgearSkin = skin;
    SaveControl_LoadExtraBlock(save, SAVE_EXTRA_ID_CGEAR_PICTURE, work->heapId, skin, 0x2800);
    MI_CpuCopy8(buffer, skin, GAME_SYNC_CGEAR_SKIN_SIZE);
    CGearSettings_SetSkinCrc(CGearSettings_GetFromSave(save), crc);
    GameData_StartSaveBlock(work->gameData, SAVE_EXTRA_ID_CGEAR_PICTURE);
    GameSync_ChangeState(work, GameSync_StateWaitCGearSave, 882);
}

static void GameSync_StatePokedexSaved(GameSyncWork *work) {
    work->getPokedex = FALSE;
    GFL_HeapFree(work->pokedexSkin);
    work->busy = FALSE;
    work->pokedexSkin = NULL;
    GameSync_ChangeState(work, GameSync_StateCleanupDownload, 893);
}

static void GameSync_StateWaitPokedexSave(GameSyncWork *work) {
    SaveControl *save = GameData_GetSaveControl(work->gameData);

    if (GameData_UpdateSaveBlock(work->gameData, SAVE_EXTRA_ID_POKEDEX_SKIN) == SAVE_RESULT_OK) {
        freeIntermediateSaveExtraBlksAfterLoad2(save, SAVE_EXTRA_ID_POKEDEX_SKIN);
        GameSync_ChangeState(work, GameSync_StatePokedexSaved, 903);
    }
}

static void GameSync_StatePokedexDownloaded(GameSyncWork *work) {
    SaveControl *save = GameData_GetSaveControl(work->gameData);
    u8 *buffer = GameSyncDownload_GetBuffer(work->download);
    u16 crc = getCRC16(buffer, GAME_SYNC_POKEDEX_SKIN_SIZE);

    if (crc != *(u16 *)(buffer + GAME_SYNC_POKEDEX_SKIN_SIZE)) {
        work->error = GAME_SYNC_ERROR_DOWNLOAD;
        GameSync_ChangeState(work, GameSync_StateError, 917);
        return;
    }
    work->busy = TRUE;
    work->pokedexSkin = GFL_HeapAllocate(work->heapId, 0x6800, FALSE, "gsync_state.c", 922);
    SaveControl_LoadExtraBlock(save, SAVE_EXTRA_ID_POKEDEX_SKIN, work->heapId, work->pokedexSkin, 0x6800);
    MI_CpuCopy8(buffer, work->pokedexSkin, GAME_SYNC_POKEDEX_SKIN_SIZE);
    PokedexSkinSave_SetValid(work->pokedexSkin, TRUE);
    GameData_StartSaveBlock(work->gameData, SAVE_EXTRA_ID_POKEDEX_SKIN);
    GameSync_ChangeState(work, GameSync_StateWaitPokedexSave, 928);
}

static void GameSync_StateWaitMusicalImport(GameSyncWork *work) {
    if (MusicalDistribution_WriteStep(work->musical)) {
        work->busy = FALSE;
        work->musical = NULL;
        GameSync_ChangeState(work, GameSync_StateCleanupDownload, 939);
    }
}

// Checks the musical's CRC, after it at the end of the file, and imports it
static void GameSync_MusicalDownloaded(GameSyncWork *work, int size) {
    u16 *buffer;
    int crcIndex;
    u16 crc;

    work->getMusical = FALSE;
    buffer = GameSyncDownload_GetBuffer(work->download);
    crcIndex = size / 2;
    if (size > GAME_SYNC_MUSICAL_SIZE_MAX) {
        work->error = GAME_SYNC_ERROR_DOWNLOAD;
        GameSync_ChangeState(work, GameSync_StateError, 956);
        return;
    }
    crc = getCRC16(buffer, size);
    if (crc != buffer[crcIndex]) {
        work->error = GAME_SYNC_ERROR_DOWNLOAD;
        GameSync_ChangeState(work, GameSync_StateError, 962);
        return;
    }
    work->busy = TRUE;
    work->musical = MusicalDistribution_StartWrite(work->gameData, buffer, size, work->heapId);
    GameSync_ChangeState(work, GameSync_StateWaitMusicalImport, 968);
}

static void GameSync_StateWaitDownloadCleanup(GameSyncWork *work) {
    if (GameSyncDownload_IsSucceeded(work->download)) {
        if (GameSyncDownload_IsFailed(work->download)) {
            work->error = GAME_SYNC_ERROR_DOWNLOAD;
            GameSync_ChangeState(work, GameSync_StateError, 981);
            return;
        }
        GameSyncDownload_Free(work->download);
        work->download = NULL;
        if (work->progress < 100) {
            work->progress += 10;
        }
        GameSyncDisplay_SetProgress(work->disp, work->progress);
        GameSync_ChangeState(work, GameSync_StateNextDownload, 994);
    }
}

static void GameSync_StateDownloaded(GameSyncWork *work) {
    switch (work->downloadKind) {
    case GAME_SYNC_DOWNLOAD_CGEAR:
        GameSync_ChangeState(work, GameSync_StateCGearDownloaded, 1002);
        break;
    case GAME_SYNC_DOWNLOAD_MUSICAL:
        GameSync_MusicalDownloaded(work, GameSyncDownload_GetFileSize(work->download) - 2);
        break;
    case GAME_SYNC_DOWNLOAD_POKEDEX:
        GameSync_ChangeState(work, GameSync_StatePokedexDownloaded, 1010);
        break;
    }
}

static void GameSync_StateWaitFile(GameSyncWork *work) {
    if (GameSyncDownload_IsFailed(work->download)) {
        work->error = GAME_SYNC_ERROR_DOWNLOAD;
        GameSync_ChangeState(work, GameSync_StateError, 1022);
        return;
    }
    if (GameSyncDownload_IsSucceeded(work->download)) {
        GameSyncDownload_ResetTimer(work->download);
        GameSync_ChangeState(work, GameSync_StateDownloaded, 1033);
    }
}

static void GameSync_StateGetFile(GameSyncWork *work) {
    if (GameSyncDownload_GetFile(work->download)) {
        GameSync_ChangeState(work, GameSync_StateWaitFile, 1042);
        return;
    }
    work->error = GAME_SYNC_ERROR_DOWNLOAD;
    GameSync_ChangeState(work, GameSync_StateError, 1046);
}

static void GameSync_StateWaitFileList(GameSyncWork *work) {
    if (GameSyncDownload_IsFailed(work->download)) {
        work->error = GAME_SYNC_ERROR_DOWNLOAD;
        GameSync_ChangeState(work, GameSync_StateError, 1055);
        return;
    }
    if (GameSyncDownload_IsSucceeded(work->download)) {
        if (GameSyncDownload_GetFileSize(work->download) == 0) {
            work->error = GAME_SYNC_ERROR_DOWNLOAD;
            GameSync_ChangeState(work, GameSync_StateError, 1064);
            return;
        }
        GameSyncDownload_ResetTimer(work->download);
        GameSync_ChangeState(work, GameSync_StateGetFile, 1070);
    }
}

static void GameSync_StateGetFileList(GameSyncWork *work) {
    if (GameSyncDownload_GetFileList(work->download)) {
        GameSync_ChangeState(work, GameSync_StateWaitFileList, 1078);
        return;
    }
    work->error = GAME_SYNC_ERROR_DOWNLOAD;
    GameSync_ChangeState(work, GameSync_StateError, 1082);
}

static void GameSync_StateSetAttribute(GameSyncWork *work) {
    if (GameSyncDownload_IsSucceeded(work->download)) {
        if (GameSyncDownload_IsFailed(work->download)) {
            work->error = GAME_SYNC_ERROR_DOWNLOAD;
            GameSync_ChangeState(work, GameSync_StateError, 1093);
            return;
        }
        switch (work->downloadKind) {
        case GAME_SYNC_DOWNLOAD_CGEAR:
            if (GameSyncDownload_SetAttribute(work->download, "CGEAR2_E", work->getCGear)) {
                GameSync_ChangeState(work, GameSync_StateGetFileList, 1100);
                return;
            }
            work->error = GAME_SYNC_ERROR_DOWNLOAD;
            GameSync_ChangeState(work, GameSync_StateError, 1104);
            return;
        case GAME_SYNC_DOWNLOAD_MUSICAL:
            if (GameSyncDownload_SetAttribute(work->download, "MUSICAL_E", work->getMusical)) {
                GameSync_ChangeState(work, GameSync_StateGetFileList, 1109);
                return;
            }
            work->error = GAME_SYNC_ERROR_DOWNLOAD;
            GameSync_ChangeState(work, GameSync_StateError, 1113);
            return;
        case GAME_SYNC_DOWNLOAD_POKEDEX:
            if (GameSyncDownload_SetAttribute(work->download, "ZUKAN_E", work->getPokedex)) {
                GameSync_ChangeState(work, GameSync_StateGetFileList, 1118);
                return;
            }
            work->error = GAME_SYNC_ERROR_DOWNLOAD;
            GameSync_ChangeState(work, GameSync_StateError, 1122);
            return;
        }
    }
}

static void GameSync_StateStartDownload(GameSyncWork *work) {
    switch (work->downloadKind) {
    case GAME_SYNC_DOWNLOAD_CGEAR:
        work->download = GameSyncDownload_Create(work->heapId, CGearPictureSave_GetSize() + 4);
        break;
    case GAME_SYNC_DOWNLOAD_MUSICAL:
        work->download = GameSyncDownload_Create(work->heapId, 0x20000);
        break;
    case GAME_SYNC_DOWNLOAD_POKEDEX:
        work->download = GameSyncDownload_Create(work->heapId, PokedexSkinSave_GetSize() + 4);
        break;
    }
    if (GameSyncDownload_Init(work->download)) {
        GameSync_ChangeState(work, GameSync_StateSetAttribute, 1149);
        return;
    }
    work->error = GAME_SYNC_ERROR_DOWNLOAD;
    GameSync_ChangeState(work, GameSync_StateError, 1153);
}

// Downloads the next of the files the Dream World sent, or takes the Pokémon back once they are done
static void GameSync_StateNextDownload(GameSyncWork *work) {
    if (work->getCGear) {
        work->downloadKind = GAME_SYNC_DOWNLOAD_CGEAR;
        GameSync_ChangeState(work, GameSync_StateStartDownload, 1162);
    } else if (work->getMusical) {
        work->downloadKind = GAME_SYNC_DOWNLOAD_MUSICAL;
        GameSync_ChangeState(work, GameSync_StateStartDownload, 1167);
    } else if (work->getPokedex) {
        work->downloadKind = GAME_SYNC_DOWNLOAD_POKEDEX;
        GameSync_ChangeState(work, GameSync_StateStartDownload, 1172);
    } else {
        GameSync_ChangeState(work, GameSync_StateReceive, 1175);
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
static void GameSync_AddForestPokemon(GameSyncWork *work, DreamWorldSave *dreamWorld, int species, int sex, int form,
                                      int move, int actorType) {
    u8 forestActorType = actorType;

    if (species != SPECIES_NONE && species <= SPECIES_GENESECT) {
        WalkingPokemonData *data = LoadWalkingPokemonData(work->heapId);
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
        if (IsFieldPokemonSpriteHugeBillboard(work->gameData, data, species, sex, modelForm)) {
            kind = SYMBOL_KIND_FREE_LARGE;
        }
        if (forestActorType > 8) {
            forestActorType = 0;
        }
        if (GetFieldPokemonActorLUTIndex_(data, species, sex, modelForm) != WALKING_POKEMON_INDEX_NONE) {
            SymbolSave_AddPokemon(getAreaNPCData(work->save), species, move, sex, modelForm, forestActorType, kind);
        }
        FreeWalkingPokemonData(data);
    }
}

static void GameSync_AddForestPokemonList(GameSyncWork *work, DreamWorldSave *dreamWorld, GameSyncResult *result) {
    int i;

    for (i = 0; i < 10; i++) {
        if (result->pokemon[i].species == SPECIES_NONE) {
            break;
        }
        GameSync_AddForestPokemon(work, dreamWorld, result->pokemon[i].species, result->pokemon[i].sex,
                                  result->pokemon[i].form, result->pokemon[i].move, result->pokemon[i].actorType);
    }
}

static void GameSync_SetFloatItems(GameSyncWork *work, GameSyncResult *result) {
    int i;

    for (i = 0; i < 20; i++) {
        u16 item = result->items[i];

        if (item != ITEM_NONE && result->itemCounts[i] != 0 && item <= GAME_SYNC_ITEM_MAX) {
            GameSyncDisplay_SetFloatItem(work->disp, i, item);
        }
    }
}

static void GameSync_ReadResult(GameSyncWork *work, DreamWorldSave *dreamWorld, GameSyncResult *result,
                                GameSyncResponse *response) {
    int i;

    if (response->status != GAME_SYNC_RESPONSE_STATUS_OK) {
        work->error = response->status;
        GameSync_ChangeState(work, GameSync_StateError, 1323);
        return;
    }
    if (!result->skipUpdate && result->id != DreamWorldSave_GetLastResultID(dreamWorld)) {
        work->resultId = result->id;
        work->getMusical = result->musical;
        work->getCGear = result->cgear;
        work->getPokedex = result->dex;
        work->levels = result->levels;
        if (work->getCGear) {
            work->downloadFlags |= GAME_SYNC_DOWNLOAD_FLAG_CGEAR;
        }
        if (work->getMusical) {
            work->downloadFlags |= GAME_SYNC_DOWNLOAD_FLAG_MUSICAL;
        }
        if (work->getPokedex) {
            work->downloadFlags |= GAME_SYNC_DOWNLOAD_FLAG_POKEDEX;
        }
        for (i = 0; i < 10; i++) {
            if (result->pokemon[i].species == SPECIES_NONE) {
                break;
            }
            GameSyncDisplay_SetFloatPokemon(work->disp, i + GAME_SYNC_DISPLAY_FLOAT_ITEM_COUNT,
                                            result->pokemon[i].species, result->pokemon[i].form,
                                            result->pokemon[i].sex);
        }
        work->hasItems = GameSync_HasItems(dreamWorld, result);
        GameSync_SetFloatItems(work, result);
        GameSyncDisplay_LoadFloatGraphics(work->disp);
    } else {
        work->hasItems = FALSE;
    }
    GameSync_StateNextDownload(work);
}

static BOOL GameSync_AreAccountItemsUnique(GameSyncWork *work) {
    int i;
    int j;
    GameSyncAccountInfo *info;

    getDreamWorldStuffAddress(work->save);
    info = &work->param->accountInfo;
    for (i = 0; i < 20; i++) {
        for (j = i + 1; j < 20; j++) {
            if (info->items[i] != ITEM_NONE && info->items[j] == info->items[i]) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

static void GameSync_StateWaitResult(GameSyncWork *work) {
    if (GameSync_IsOnline(work) && !GameSync_HasAccountPokemon(work)) {
        if (work->progress < 30) {
            work->progress++;
        }
        GameSyncDisplay_SetProgress(work->disp, work->progress);
        if (!GameSync_CheckHttpStatus(work, NHttpRap_GetStatus(work->http)) && NHttpRap_Poll(work->http) == 0) {
            GameSyncResponse *response = NHttpRap_GetAnswer(work->http);
            DreamWorldSave *dreamWorld = getDreamWorldStuffAddress(work->save);
            GameSyncResult *result = &response->body.result;

            work->result = GFL_HeapAllocate(work->heapId, sizeof(GameSyncResult), TRUE, "gsync_state.c", 1438);
            MI_CpuCopy8(result, work->result, sizeof(GameSyncResult));
            GameSync_ReadResult(work, dreamWorld, result, response);
        }
        return;
    }
    work->frames++;
    if (work->progress < 30) {
        work->progress++;
    }
    if (work->frames == 360) {
        GameSyncMessage_LoadString(work->msg, GameSyncMenu_Text_MustSetUpGame);
        GameSyncMessage_PrintInfo(work->msg);
    } else if (work->frames == 720) {
        GameSyncMessage_LoadString(work->msg, GameSyncMenu_Text_PleaseReadInstructionBooklet);
        GameSyncMessage_PrintInfo(work->msg);
    } else if (work->frames == 1080) {
        if (GameSync_IsNewAccount(work)) {
            GameSyncMessage_ClearInfo(work->msg);
        }
        if (GameSync_AreAccountItemsUnique(work)) {
            GameSync_ChangeState(work, GameSync_StateReceive, 1463);
        } else {
            work->error = 9;
            GameSync_ChangeState(work, GameSync_StateError, 1468);
        }
    }
    GameSyncDisplay_SetProgress(work->disp, work->progress);
}

static void GameSync_StateRequestResult(GameSyncWork *work) {
    if (GameSync_IsOnline(work) && !GameSync_HasAccountPokemon(work)) {
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_SAVEDATA_DOWNLOAD, work->http) &&
            NHttpRap_StartRequest(work->http) == 0) {
            GameSync_ChangeState(work, GameSync_StateWaitResult, 1480);
        }
        return;
    }
    if (GameSync_IsNewAccount(work)) {
        work->frames = 0;
        GameSyncMessage_LoadString(work->msg, GameSyncMenu_Text_CanLetPokemonPlay);
        GameSyncMessage_PrintInfo(work->msg);
    } else {
        work->frames = 1070;
    }
    GameSync_ChangeState(work, GameSync_StateWaitResult, 1493);
}

static void GameSync_StateWaitWakeMessage(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg)) {
        GameSync_ChangeState(work, GameSync_StateRequestResult, 1502);
    }
}

static void GameSync_StateWake(GameSyncWork *work) {
    GameSyncMessage_PrintStream(work->msg, GameSyncMenu_Text_PokemonBeingWokenUp);
    GameSyncMessage_StartWaitIcon(work->msg);
    GameSyncDisplay_DeleteActor(work->disp, 8);
    GameSyncDisplay_StartWave(work->disp);
    GameSyncDisplay_StartFade(work->disp, TRUE);
    GameSyncDisplay_SetActorSequence(work->disp, 6, 5);
    GameSyncDisplay_CreateActor(work->disp, 0);
    GameSyncDisplay_CreateActor(work->disp, 12);
    GameSyncDisplay_CreateActor(work->disp, 13);
    GFL_SoundSEPlay(SEQ_SE_SYS_24);
    GameSync_ChangeState(work, GameSync_StateWaitWakeMessage, 1523);
}

static void GameSync_StateWaitTooSoon(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        GameSync_ChangeState(work, GameSync_StateEnd, 1536);
    }
}

static void GameSync_StateTooSoon(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg)) {
        GameSyncMessage_PrintStream(work->msg, GameSyncMenu_Text_GameSyncHasRun);
        GameSync_ChangeState(work, GameSync_StateWaitTooSoon, 1550);
    }
}

static void GameSync_StateWaitNoRoomMessage(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        GameSync_ChangeState(work, GameSync_StateEnd, 1561);
    }
}

static void GameSync_StateNoRoom(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg)) {
        GameSyncMessage_PrintStream(work->msg, GameSyncMenu_Text_PcFullMustHave);
        GameSync_ChangeState(work, GameSync_StateWaitNoRoomMessage, 1574);
    }
}

// Whether to wake the Pokémon, with the sound of its sleep
static void GameSync_StateWakeAnswer(GameSyncWork *work) {
    if (work->seTimer % 110 == 0) {
        GFL_SoundSEPlay(SEQ_SE_SYS_26);
    }
    work->seTimer++;
    if (AppTaskMenu_IsFlashFinished(work->yesNumber)) {
        if (AppTaskMenu_GetCursorPosition(work->yesNumber) == 0) {
            if (!BoxSaveAccessor_GetNextFreeBoxSlot(work->boxes, &work->boxTray, &work->boxPosition)) {
                GameSync_ChangeState(work, GameSync_StateNoRoom, 1599);
            } else {
                GameSync_ChangeState(work, GameSync_StateWake, 1602);
            }
        } else {
            GameSync_ChangeState(work, GameSync_StateEnd, 1606);
        }
        GameSyncMessage_ClearMessage(work->msg);
        AppTaskMenu_Free(work->yesNumber);
        reg_G2S_DB_BLDCNT = 0;
        work->yesNumber = NULL;
    }
}

static void GameSync_StateWakeAsk(GameSyncWork *work) {
    if (work->seTimer % 110 == 0) {
        GFL_SoundSEPlay(SEQ_SE_SYS_26);
    }
    work->seTimer++;
    if (GameSyncMessage_IsPrintFinished(work->msg)) {
        work->yesNumber = GameSyncMessage_CreateYesNumber(work->msg, GAME_SYNC_YESNO_POSITION_UPPER);
        GameSync_ChangeState(work, GameSync_StateWakeAnswer, 1634);
    }
}

static void GameSync_StateWakeShow(GameSyncWork *work) {
    GameSyncMessage_ClearMessage(work->msg);
    GameSyncDisplay_CreateActor(work->disp, 0);
    GameSyncDisplay_CreateActor(work->disp, 12);
    GameSyncDisplay_CreateActor(work->disp, 6);
    GameSyncDisplay_CreateActor(work->disp, 8);
    if (DreamWorldSave_CountItems(getDreamWorldStuffAddress(work->save)) != 0) {
        GameSyncMessage_PrintStream(work->msg, GameSyncMenu_Text_HaventYetReceivedItems);
    } else {
        GameSyncMessage_PrintStream(work->msg, GameSyncMenu_Text_OkWakeUpPokemon);
    }
    GameSync_ChangeState(work, GameSync_StateWakeAsk, 1660);
}

static void GameSync_StateWaitAccountMessage(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg)) {
        GameSync_ChangeState(work, GameSync_StateWakeShow, 1725);
    }
}

static void GameSync_StateShowIdNext(GameSyncWork *work) {
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
        GameSyncMessage_ClearInfo(work->msg);
        DreamWorldSave_SetIDShown(getDreamWorldStuffAddress(work->save), TRUE);
        work->idShown = TRUE;
        GameSync_ChangeState(work, GameSync_StateCheckDate, 1746);
    }
}

static void GameSync_StateShowIdWait(GameSyncWork *work) {
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
        GameSyncMessage_LoadString(work->msg, GameSyncMenu_Text_AccessPokemonGlobalLink);
        GameSyncMessage_PrintInfoAt(work->msg, 7, 14);
        GameSync_ChangeState(work, GameSync_StateShowIdNext, 1755);
    }
}

// Shows the Game Sync ID
static void GameSync_StateShowId(GameSyncWork *work) {
    GameSyncMessage_FormatGameSyncId(work->msg, PlayerInfo_GetProfileId(GetGameDataPlayerInfo(work->param->gameData)));
    GameSyncMessage_PrintLoaded(work->msg, TRUE);
    GameSyncMessage_LoadString(work->msg, GameSyncMenu_Text_GameSyncIdHas);
    GameSyncMessage_PrintInfoAt(work->msg, 7, 14);
    GameSync_ChangeState(work, GameSync_StateShowIdWait, 1767);
}

static void GameSync_StateWaitCreate(GameSyncWork *work) {
    if (GFL_NetIsInitialized()) {
        if (!GameSync_CheckHttpStatus(work, NHttpRap_GetStatus(work->http)) && NHttpRap_Poll(work->http) == 0) {
            GameSyncResponse *response;

            GameSyncDisplay_DeleteActor(work->disp, 13);
            response = NHttpRap_GetAnswer(work->http);
            if (response->status == 2) {
                GameSync_ChangeState(work, GameSync_StateCheckDate, 1799);
            } else if (response->status == GAME_SYNC_RESPONSE_STATUS_OK) {
                GameSyncMessage_ClearMessage(work->msg);
                GameSync_ChangeState(work, GameSync_StateShowId, 1803);
            } else {
                work->error = response->status;
                GameSync_ChangeState(work, GameSync_StateError, 1807);
            }
        }
    } else {
        GameSync_ChangeState(work, GameSync_StateCheckDate, 1813);
    }
}

// Creates the account, sending the save data
static void GameSync_StateCreate(GameSyncWork *work) {
    u32 size;
    void *data;

    if (GFL_NetIsInitialized()) {
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_ACCOUNT_CREATE_UPLOAD, work->http)) {
            data = SaveControl_GetUploadData(work->save, &size);
            NHTTPSetPostDataRaw(NHttpRap_GetConnection(work->http), data, 0x80000);
            GameSyncDisplay_CreateActor(work->disp, 13);
            if (NHttpRap_StartRequest(work->http) == 0) {
                GameSync_ChangeState(work, GameSync_StateWaitCreate, 1841);
            }
        }
    } else if (GCTX_HIDGetPressedKeys() || GFL_HIDIsTouchPressed()) {
        GameSync_ChangeState(work, GameSync_StateWaitCreate, 1847);
    }
}

static void GameSync_StateWaitNotDreamingMessage(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        GameSync_ChangeState(work, GameSync_StateWaitAccountMessage, 1890);
    }
}

static void GameSync_StateNotDreaming(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg)) {
        GameSyncMessage_PrintStream(work->msg, GameSyncMenu_Text_PokemonNotDreamingYet);
        GameSync_ChangeState(work, GameSync_StateWaitNotDreamingMessage, 1908);
    }
}

static void GameSync_StateWaitDreamingNowMessage(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        GameSync_ChangeState(work, GameSync_StateEnd, 1921);
    }
}

static void GameSync_StateDreamingNow(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg)) {
        GameSyncMessage_PrintStream(work->msg, GameSyncMenu_Text_PokemonDreaming);
        GameSync_ChangeState(work, GameSync_StateWaitDreamingNowMessage, 1939);
    }
}

// Goes on by the account's state and whether this proc sends or receives
static void GameSync_HandleAccount(GameSyncWork *work, u16 status, GameSyncResponse *response) {
    switch (response->status) {
    case GAME_SYNC_RESPONSE_STATUS_OK:
        switch (work->param->gameSyncResult) {
        case GAME_SYNC_RESULT_NONE:
            if (status == 0) {
                GameSync_ChangeState(work, GameSync_StateWaitAccountMessage, 1967);
            } else if (status == 3) {
                GameSync_ChangeState(work, GameSync_StateWaitAccountMessage, 1970);
            } else if (status == GAME_SYNC_ACCOUNT_STATUS_NOT_DREAMING) {
                GameSync_ChangeState(work, GameSync_StateNotDreaming, 1974);
            } else if (status == GAME_SYNC_ACCOUNT_STATUS_DREAMING) {
                GameSync_ChangeState(work, GameSync_StateDreamingNow, 1978);
            } else if (status == 4) {
                GameSync_ChangeState(work, GameSync_StateWaitAccountMessage, 1981);
            } else {
                GameSync_ChangeState(work, GameSync_StateWaitAccountMessage, 1986);
            }
            break;
        case GAME_SYNC_RESULT_WIFI_SETTINGS:
            if (!work->idShown) {
                GameSync_ChangeState(work, GameSync_StateShowId, 1991);
            } else {
                GameSync_ChangeState(work, GameSync_StateCheckDate, 1994);
            }
            break;
        }
        break;
    case 5:
        if (work->param->gameSyncResult == GAME_SYNC_RESULT_WIFI_SETTINGS) {
            GameSync_ChangeState(work, GameSync_StateCheckDate, 2002);
        } else {
            work->error = response->status;
            GameSync_ChangeState(work, GameSync_StateError, 2006);
        }
        break;
    case 8:
        switch (work->param->gameSyncResult) {
        case GAME_SYNC_RESULT_NONE:
            GameSync_ChangeState(work, GameSync_StateWaitAccountMessage, 2013);
            break;
        case GAME_SYNC_RESULT_WIFI_SETTINGS:
            GameSync_ChangeState(work, GameSync_StateCreate, 2017);
            break;
        }
        break;
    default:
        work->error = response->status;
        GameSync_ChangeState(work, GameSync_StateError, 2023);
        break;
    }
}

static void GameSync_StateWaitAccount(GameSyncWork *work) {
    if (GFL_NetIsInitialized()) {
        if (!GameSync_CheckHttpStatus(work, NHttpRap_GetStatus(work->http)) && NHttpRap_Poll(work->http) == 0) {
            GameSyncResponse *response = NHttpRap_GetAnswer(work->http);

            MI_CpuCopy8(&response->body.accountInfo, &work->param->accountInfo, sizeof(GameSyncAccountInfo));
            work->param->hasAccountInfo = TRUE;
            GameSync_HandleAccount(work, response->body.accountInfo.status, response);
        }
    } else {
        GameSync_ChangeState(work, GameSync_StateWaitAccountMessage, 2063);
    }
}

static void GameSync_StateRequestAccount(GameSyncWork *work) {
    GameSyncMessage_Print(work->msg, GameSyncMenu_Text_PleaseWaitMoment);
    GameSyncMessage_StartWaitIcon(work->msg);
    if (GFL_NetIsInitialized()) {
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_ACCOUNT_PLAYSTATUS, work->http) &&
            NHttpRap_StartRequest(work->http) == 0) {
            GameSync_ChangeState(work, GameSync_StateWaitAccount, 2085);
        }
    } else if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
        GameSync_ChangeState(work, GameSync_StateWaitAccount, 2092);
    }
}

static void GameSync_StateWaitNoPokemonMessage(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        work->param->gameSyncResult = GAME_SYNC_RESULT_ACCOUNT;
        GameSyncMessage_ClearMessage(work->msg);
        GameSync_ChangeState(work, GameSync_StateFadeOut, 2115);
    }
}

static void GameSync_StateNoPokemon(GameSyncWork *work) {
    GameSyncMessage_PrintStream(work->msg, GameSyncMenu_Text_ThereNoPokemonPc);
    GameSync_ChangeState(work, GameSync_StateWaitNoPokemonMessage, 2130);
}

static void GameSync_StateWaitSpeciesFlags(GameSyncWork *work) {
    if (GFL_NetIsInitialized()) {
        if (!GameSync_CheckHttpStatus(work, NHttpRap_GetStatus(work->http)) && NHttpRap_Poll(work->http) == 0) {
            GameSyncResponse *response = NHttpRap_GetAnswer(work->http);
            u32 status = response->status;

            if (status == GAME_SYNC_RESPONSE_STATUS_OK || status == 8) {
                MI_CpuCopy8(response->body.sendableSpecies, work->param->sendableSpecies,
                            sizeof(work->param->sendableSpecies));
                work->param->gameSyncResult = GAME_SYNC_RESULT_SELECT_POKEMON;
                GameSync_ChangeState(work, GameSync_StateFadeOut, 2162);
            } else {
                work->error = status;
                GameSync_ChangeState(work, GameSync_StateError, 2173);
            }
        }
    } else {
        work->param->gameSyncResult = GAME_SYNC_RESULT_SELECT_POKEMON;
        GameSync_ChangeState(work, GameSync_StateFadeOut, 2180);
    }
}

// Game Sync runs once a day, and not while the adventure save's countdown runs once the ID was shown
static void GameSync_StateCheckDate(GameSyncWork *work) {
    RTCDate last;
    RTCDate today;
    u32 date;

    if (hasFullDayMinutesPassed(getSaveAdventureTimeBlock(work->save)) && work->idShownSaved) {
        GameSync_ChangeState(work, GameSync_StateTooSoon, 2199);
        return;
    }
    date = DreamWorldSave_GetSyncDate(getDreamWorldStuffAddress(work->save));
    last.year = (u8)(date >> 24);
    last.month = (u8)(date >> 16);
    last.day = (u8)(date >> 8);
    last.week = (u8)date;
    RTC_GetCachedDate(&today);
    if (RTC_GetDayOfYear(&last) == RTC_GetDayOfYear(&today)) {
        GameSync_ChangeState(work, GameSync_StateTooSoon, 2212);
        return;
    }
    if (GFL_NetIsInitialized()) {
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_SLEEPILY_BITLIST, work->http) &&
            NHttpRap_StartRequest(work->http) == 0) {
            GameSync_ChangeState(work, GameSync_StateWaitSpeciesFlags, 2220);
        }
    } else if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
        GameSync_ChangeState(work, GameSync_StateWaitSpeciesFlags, 2227);
    }
}

static void GameSync_StateWaitSentMessage(GameSyncWork *work) {
    if (work->seTimer % 110 == 0) {
        GFL_SoundSEPlay(SEQ_SE_SYS_26);
    }
    work->seTimer++;
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
        GameSync_ChangeState(work, GameSync_StateEnd, 2249);
    }
}

static void GameSync_StateWaitSentText(GameSyncWork *work) {
    if (GameSyncMessage_IsPrintFinished(work->msg)) {
        GameSync_ChangeState(work, GameSync_StateWaitSentMessage, 2267);
    }
}

static void GameSync_StateSent(GameSyncWork *work) {
    if (work->auxBuffer != NULL) {
        GFL_HeapFree(work->auxBuffer);
        work->auxBuffer = NULL;
    }
    work->progress = 100;
    GameSyncDisplay_SetProgress(work->disp, 100);
    GameSyncMessage_FormatPokemonNumber(work->msg, GameSyncMenu_Text_FellAsleepItsSleeping, 0, work->pkm);
    GameSyncMessage_PrintLoaded(work->msg, FALSE);
    GameSyncDisplay_CreateActor(work->disp, 8);
    GameSyncDisplay_StartFade(work->disp, FALSE);
    GameSyncDisplay_CreateActor(work->disp, 0);
    GameSyncDisplay_SetActorSequence(work->disp, 4, 6);
    GameSyncDisplay_DeleteActor(work->disp, 13);
    GFL_SoundSEPlay(SEQ_SE_SYS_25);
    GameSync_ChangeState(work, GameSync_StateWaitSentText, 2301);
}

static void GameSync_StateWaitSendSave(GameSyncWork *work) {
    if (work->progress < 100) {
        work->progress++;
    }
    GameSyncDisplay_SetProgress(work->disp, work->progress);
    switch (GameData_UpdateSave(work->gameData)) {
    case SAVE_RESULT_LAST:
        if (work->dreamWorldCopy != NULL) {
            GFL_HeapFree(work->dreamWorldCopy);
            work->dreamWorldCopy = NULL;
        }
        break;
    case SAVE_RESULT_NG:
        NetState_RecordError(0, 0, 0, 1011);
        NetState_SetError(0);
        break;
    case SAVE_RESULT_OK:
        work->saving = FALSE;
        GameSync_ChangeState(work, GameSync_StateSent, 2342);
        break;
    }
}

// Marks the Pokémon as sent and saves
static void GameSync_StateSendSave(GameSyncWork *work) {
    DreamWorldSave *dreamWorld = getDreamWorldStuffAddress(work->save);
    RTCDate date;

    work->pkmTaken = FALSE;
    RTC_GetCachedDate(&date);
    DreamWorldSave_SetSyncDate(dreamWorld,
                               (date.year << 24) | ((date.month & 0xff) << 16) | ((date.day & 0xff) << 8) | date.week);
    if (DreamWorldSave_GetResultIndex(dreamWorld) != DREAM_WORLD_RESULT_INDEX_NONE) {
        DreamWorldSave_SetFlag(dreamWorld, 1);
        DreamWorldSave_SetResultIndex(dreamWorld, 126);
    }
    work->progress = 50;
    RecordAddOne(GameData_GetRecords(work->gameData), 119);
    JoinAvenue_RecordActivity(28);
    work->saving = TRUE;
    GameData_StartSave(work->gameData);
    GameSync_ChangeState(work, GameSync_StateWaitSendSave, 2391);
}

static void GameSync_StateWaitUpload(GameSyncWork *work) {
    getDreamWorldStuffAddress(work->save);
    GameSyncDisplay_UpdateFloats(work->disp);
    if (GameSync_IsNewAccount(work)) {
        if (work->frames == 0) {
            GameSyncMessage_LoadString(work->msg, GameSyncMenu_Text_CanLetPokemonPlay);
            GameSyncMessage_PrintInfo(work->msg);
        } else if (work->frames == 360) {
            GameSyncMessage_LoadString(work->msg, GameSyncMenu_Text_MustSetUpGame);
            GameSyncMessage_PrintInfo(work->msg);
        } else if (work->frames == 720) {
            GameSyncMessage_LoadString(work->msg, GameSyncMenu_Text_PleaseReadInstructionBooklet);
            GameSyncMessage_PrintInfo(work->msg);
        }
        work->frames++;
    }
    if (GameSync_IsOnline(work)) {
        if (work->progress < 50) {
            work->progress++;
        }
        GameSyncDisplay_SetProgress(work->disp, work->progress);
        if (!GameSync_CheckHttpStatus(work, NHttpRap_GetStatus(work->http)) && NHttpRap_Poll(work->http) == 0) {
            GameSyncResponse *response = NHttpRap_GetAnswer(work->http);

            if (GameSync_IsNewAccount(work)) {
                GameSyncMessage_ClearInfo(work->msg);
            }
            if (response->status == GAME_SYNC_RESPONSE_STATUS_OK) {
                GameSync_ChangeState(work, GameSync_StateSendSave, 2456);
                return;
            }
            work->error = response->status;
            GameSync_ChangeState(work, GameSync_StateError, 2460);
        }
        return;
    }
    GameSyncDisplay_SetProgress(work->disp, work->idleProgress);
    if (++work->idleProgress == 100) {
        if (GameSync_IsNewAccount(work)) {
            GameSyncMessage_ClearInfo(work->msg);
        }
        GameSync_ChangeState(work, GameSync_StateSendSave, 2474);
    }
}

static void GameSync_StateUpload(GameSyncWork *work) {
    u32 size;

    getDreamWorldStuffAddress(work->save);
    if (GameSyncMessage_IsPrintFinished(work->msg)) {
        work->frames = 0;
        if (GameSync_IsOnline(work)) {
            if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_SAVEDATA_UPLOAD, work->http)) {
                void *data = SaveControl_GetUploadData(work->save, &size);

                NHTTPSetPostDataRaw(NHttpRap_GetConnection(work->http), data, 0x80000);
                GameSyncDisplay_SetProgress(work->disp, 0);
                work->progress = 0;
                if (NHttpRap_StartRequest(work->http) == 0) {
                    GameSync_ChangeState(work, GameSync_StateWaitUpload, 2505);
                }
            }
        } else {
            GameSyncDisplay_SetProgress(work->disp, 0);
            GameSync_ChangeState(work, GameSync_StateWaitUpload, 2511);
        }
    }
}

static void GameSync_StateSendAnimText(GameSyncWork *work) {
    if (--work->timer == 0) {
        GameSyncDisplay_StartWave(work->disp);
        GameSyncMessage_PrintStream(work->msg, GameSyncMenu_Text_PokemonHasBeenTucked);
        GameSyncMessage_StartWaitIcon(work->msg);
        GameSyncDisplay_StartFade(work->disp, TRUE);
        GameSyncDisplay_SetActorSequence(work->disp, 4, 5);
        GameSyncDisplay_SetActorSequence(work->disp, 0, 0);
        GameSyncDisplay_CreateActor(work->disp, 12);
        GameSyncDisplay_CreateActor(work->disp, 13);
        GFL_SoundSEPlay(SEQ_SE_SYS_24);
        GameSync_ChangeState(work, GameSync_StateUpload, 2543);
    }
}

static void GameSync_StateSendAnimLeave(GameSyncWork *work) {
    if (--work->timer == 0) {
        GameSyncDisplay_CreateActor(work->disp, 4);
        work->timer = 60;
        GameSync_ChangeState(work, GameSync_StateSendAnimText, 2560);
    }
}

static void GameSync_StateSendAnimJump(GameSyncWork *work) {
    if (--work->timer == 0) {
        GameSyncDisplay_SetActorSequence(work->disp, 0, 1);
        GameSyncDisplay_CreateActor(work->disp, 2);
        GameSyncDisplay_CreateActor(work->disp, 3);
        work->timer = 15;
        GameSync_ChangeState(work, GameSync_StateSendAnimLeave, 2582);
    }
}

static void GameSync_StateSendAnimIcon(GameSyncWork *work) {
    if (--work->timer == 0) {
        GameSyncDisplay_CreateSubActor(work->disp);
        GameSyncDisplay_StartPokemonIcon(work->disp);
        work->timer = 70;
        GameSync_ChangeState(work, GameSync_StateSendAnimJump, 2603);
    }
}

static void GameSync_StateSendShowIcon(GameSyncWork *work) {
    GameSyncDisplay_CreatePokemonIcon(work->disp, PokemonParty_GetBoxPkm(work->pkm), CELL_ACTOR_SURFACE_SUB);
    work->timer = 10;
    GameSync_ChangeState(work, GameSync_StateSendAnimIcon, 2621);
}

// Takes the Pokémon chosen out of its box into the Dream World save
static void GameSync_StateSend(GameSyncWork *work) {
    DreamWorldSave *dreamWorld = getDreamWorldStuffAddress(work->save);
    BoxPkm *boxPkm;

    if (work->pkm != NULL) {
        GFL_HeapFree(work->pkm);
        work->pkm = NULL;
    }
    boxPkm = BoxSaveAccessor_GetPkm(work->boxes, work->boxTray, work->boxPosition);
    if (boxPkm != NULL) {
        PartyPkm *pkm = boxPkmRegenToPartyPkm(boxPkm, work->heapId);

        DreamWorldSave_SetPkm(dreamWorld, pkm);
        work->pkm = pkm;
        BoxSaveAccessor_ClearPkm(work->boxes, work->boxTray, work->boxPosition);
        DreamWorldSave_SetPokemonAsleep(dreamWorld, TRUE);
        work->pkmTaken = TRUE;
    }
    GameSyncDisplay_CreateActor(work->disp, 0);
    GameSyncDisplay_CreateActor(work->disp, 12);
    GameSync_ChangeState(work, GameSync_StateSendShowIcon, 2673);
}

static void GameSync_OnDwcError(void *data, int code, int errorType, int error) {
    GameSyncWork *work = data;

    if (work->http != NULL) {
        NHttpRap_EndRequest(work->http);
        NHttpRap_Destroy(work->http);
        work->http = NULL;
    }
}

// Undoes what Game Sync changed in the Dream World save, after an error
static void GameSync_RestoreDreamWorld(GameSyncWork *work) {
    DreamWorldSave *dreamWorld = getDreamWorldStuffAddress(work->save);

    if (work->dreamWorldCopy != NULL) {
        MI_CpuCopy8(work->dreamWorldCopy, dreamWorld, DreamWorldSave_GetSize());
        GFL_HeapFree(work->dreamWorldCopy);
        work->dreamWorldCopy = NULL;
    }
    if (work->pkmTaken) {
        PartyPkm *pkm = DreamWorldSave_GetPkm(dreamWorld);

        BoxSaveAccessor_SetPkm(work->boxes, work->boxTray, work->boxPosition, PokemonParty_ToBoxPkm(pkm));
        PokemonParty_ClearPkm(pkm);
        DreamWorldSave_SetPokemonAsleep(dreamWorld, FALSE);
        work->pkmTaken = FALSE;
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

static BOOL GameSync_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    EventGameSync *pParent = param;
    GameSyncWork *work;
    s32 profileID;

    GFL_OvlLoad(OVERLAY_ID(189));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_GAME_SYNC, 0x88000);
    work = GFL_ProcInitSubsystem(proc, sizeof(GameSyncWork), HEAPID_GAME_SYNC);
    MI_CpuFill8(work, 0, sizeof(GameSyncWork));
    work->heapId = HEAPID_GAME_SYNC;
    GFL_ASSERT(pParent);
    if (pParent != NULL) {
        work->param = pParent;
        work->gameData = pParent->gameData;
        work->save = GameData_GetSaveControl(pParent->gameData);
        profileID = PlayerInfo_GetProfileId(GetGameDataPlayerInfo(pParent->gameData));
        work->boxes = GameData_GetBoxSaveAccessor(pParent->gameData);
        work->boxTray = pParent->boxTray;
        work->boxPosition = pParent->boxPosition;
        work->idShownSaved = DreamWorldSave_GetIDShown(getDreamWorldStuffAddress(work->save));
        work->idShown = work->idShownSaved;
        getDreamWorldStuffAddress(work->save);
        switch (pParent->gameSyncResult) {
        case GAME_SYNC_RESULT_NONE:
            GFL_ASSERT(profileID);
            GameSync_ChangeState(work, GameSync_StateRequestAccount, 2869);
            break;
        case GAME_SYNC_RESULT_ACCOUNT:
            GFL_ASSERT(profileID);
            GameSync_ChangeState(work, GameSync_StateSend, 2873);
            break;
        case GAME_SYNC_RESULT_CONNECT:
            GFL_ASSERT(profileID);
            GameSync_ChangeState(work, GameSync_StateSend, 2877);
            break;
        case GAME_SYNC_RESULT_WIFI_SETTINGS:
            GFL_ASSERT(profileID);
            GameSync_ChangeState(work, GameSync_StateRequestAccount, 2881);
            break;
        case GAME_SYNC_RESULT_NO_POKEMON:
            GameSync_ChangeState(work, GameSync_StateNoPokemon, 2884);
            break;
        }
        if (pParent->gameSyncResult != GAME_SYNC_RESULT_NO_POKEMON) {
            work->http = NHttpRap_Create(HEAPID_GAME_SYNC, profileID, pParent->loginBuffer);
            DWCRap_SetErrorFunc(GameSync_OnDwcError, work);
        }
    }
    work->disp = GameSyncDisplay_Create(work->heapId);
    work->msg = GameSyncMessage_Create(work->heapId, TEXT_BANK_GAME_SYNC_MENU);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->heapId);
    GFL_NetSetIconScreen(FALSE, work->heapId);
    return TRUE;
}

static BOOL GameSync_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    GameSyncWork *work = data;
    GameSyncStateFunction func = work->state;
    BOOL done = TRUE;

    if (GFL_WipeIsFinished() && !work->busy && GFL_NetErrorCheck()) {
        if (work->download != NULL) {
            GameSyncDownload_Cleanup(work->download);
        }
        NHttpRap_EndRequest(work->http);
        if (work->saving) {
            GameData_CancelSave(work->gameData);
            work->saving = FALSE;
        }
        GameSync_RestoreDreamWorld(work);
        if (work->receiving) {
            GFL_NetErrorShowWifi(41);
        }
        Wipe_SetScreenCovered(0, WIPE_COLOR_BLACK);
        Wipe_SetScreenCovered(1, WIPE_COLOR_BLACK);
        DWCRapCommon_CheckError(1, 0);
        work->param->gameSyncResult = GAME_SYNC_RESULT_RETRY_LOGIN;
        return TRUE;
    }
    if (func != NULL) {
        func(work);
        done = FALSE;
    }
    if (work->yesNumber != NULL) {
        AppTaskMenu_Update(work->yesNumber);
    }
    if (work->download != NULL) {
        GameSyncDownload_Main(work->download);
    }
    GameSyncDisplay_Main(work->disp);
    GameSyncMessage_Main(work->msg);
    return done;
}

static BOOL GameSync_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    GameSyncWork *work = data;

    if (!GFL_WipeIsFinished()) {
        return FALSE;
    }
    if (work->yesNumber != NULL) {
        AppTaskMenu_Free(work->yesNumber);
    }
    if (work->result != NULL) {
        GFL_HeapFree(work->result);
        work->result = NULL;
    }
    GameSyncMessage_Free(work->msg);
    GameSyncDisplay_Free(work->disp);
    GameSyncDownload_Free(work->download);
    if (work->musical != NULL) {
        GFL_HeapFree(work->musical);
    }
    if (work->pokedexSkin != NULL) {
        GFL_HeapFree(work->pokedexSkin);
    }
    if (work->cgearSkin != NULL) {
        GFL_HeapFree(work->cgearSkin);
    }
    if (work->pkm != NULL) {
        GFL_HeapFree(work->pkm);
    }
    if (work->auxBuffer != NULL) {
        GFL_HeapFree(work->auxBuffer);
    }
    if (GFL_NetIsInitialized()) {
        DWCRap_SetEventFunc(NULL, NULL);
    }
    if (work->http != NULL) {
        NHttpRap_Destroy(work->http);
        DWCRap_SetErrorFunc(NULL, NULL);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_GAME_SYNC);
    GFL_OvlUnload(OVERLAY_ID(189));
    return TRUE;
}
