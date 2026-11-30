#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "constants/zones.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/event/event_map_change.h"
#include "field/map/map.h"
#include "field/player/player_state.h"
#include "field/script/script.h"
#include "field/script/script_event.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "musical/musical_dress_up_system.h"
#include "musical/musical_event.h"
#include "musical/musical_program.h"
#include "musical/musical_stage_system.h"
#include "nitro/rtc.h"
#include "pml/pml_pokemon_friendship.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_event_sound.h"
#include "system/ui/ui_word_set.h"

// The event of a musical show: the dressing room, the stage and the photo, alone with three performers of the
// program or online with up to three other players
struct MusicalEventWork {
    GameSystem *gsys;
    GameData *gameData;
    MusicalCommWork *commWork;
    u32 state;
    u8 subState;
    BOOL online;
    PartyPkm *pkm;
    SaveControl *save;
    GameCommSystem *gameComm;
    Ov210Work *ov210;
    // Overlay 211's communication work
    MusicalCommFunctionWork *comm;
    MusicalDressUpParam *dressUp;
    MusicalStageParam *stage;
    MusicalShotParam *shot;
    MusicalProgram *program;
    MusicalPokemon *pokemon;
    MusicalSave *musicalSave;
    // The stage position of each Pokémon, in entry order
    u8 order[4];
    // The stage positions, from the most points to the fewest
    u8 ranking[4];
    // The stage position of the player's Pokémon
    u8 playerPosition;
    BOOL error;
};

static GameEventReturnCode MusicalEvent_Callback(GameEvent *event, u32 *state, void *data);
static void MusicalEvent_InitPokemon(MusicalEventWork *work);
static void MusicalEvent_Release(MusicalEventWork *work);
static void MusicalEvent_CreateDressUpParam(MusicalEventWork *work);
static void MusicalEvent_SendPokemon(MusicalEventWork *work);
static void MusicalEvent_CreateStageParam(MusicalEventWork *work);
static void MusicalEvent_AddLikedPropPoints(MusicalEventWork *work);
static void MusicalEvent_TakeShot(MusicalEventWork *work);
static void MusicalEvent_RecordShow(MusicalEventWork *work);
static void MusicalEvent_DrawAudienceGifts(MusicalEventWork *work);
static BOOL MusicalEvent_ReturnToField(GameEvent *event, MusicalEventWork *work);
static BOOL MusicalEvent_LeaveField(GameEvent *event, MusicalEventWork *work);
static void MusicalEvent_WarpToDressingRoom(GameEvent *event, MusicalEventWork *work);
static void MusicalEvent_WarpToHall(GameEvent *event, MusicalEventWork *work);
static void MusicalEvent_CallScript(GameEvent *event, MusicalEventWork *work, u16 scriptId);
static u8 MusicalEvent_GetNpcIndex(MusicalEventWork *work, u8 pos);
static u32 MusicalEvent_GetPlayerTrainerClass(PlayerInfo *info);
static void MusicalEvent_SetReceivedProgram(MusicalEventWork *work);

// The event's states, in work->state: online, the players' data and the program first, then the dressing room, the
// stage and the photo, each with its script on the field, and after a network error the hall again. 1 and 25 only
// go on to the next state
// 15 and 21 are unused
enum {
    MUSICAL_STATE_LEAVE_FOR_DRESS_UP,
    MUSICAL_STATE_BEFORE_DRESS_UP,
    MUSICAL_STATE_WARP_TO_HALL,
    MUSICAL_STATE_DRESS_UP,
    MUSICAL_STATE_WAIT_DRESS_UP,
    MUSICAL_STATE_STAGE,
    MUSICAL_STATE_WAIT_STAGE,
    MUSICAL_STATE_SHOT,
    MUSICAL_STATE_WAIT_SHOT,
    MUSICAL_STATE_HALL_SCRIPT,
    MUSICAL_STATE_END,
    MUSICAL_STATE_WAIT_PLAYERS,
    MUSICAL_STATE_WAIT_PROGRAM,
    MUSICAL_STATE_WARP_TO_DRESSING_ROOM,
    MUSICAL_STATE_DRESSING_ROOM_SCRIPT,
    MUSICAL_STATE_RETURN_AFTER_DRESS_UP = 16,
    MUSICAL_STATE_STAGE_SCRIPT,
    MUSICAL_STATE_LEAVE_FOR_STAGE,
    MUSICAL_STATE_RETURN_AFTER_SHOT,
    MUSICAL_STATE_SHOW_END_SCRIPT,
    MUSICAL_STATE_ERROR_RETURN_TO_FIELD = 22,
    MUSICAL_STATE_ERROR,
    MUSICAL_STATE_ERROR_WARP_TO_HALL,
    MUSICAL_STATE_ERROR_WAIT,
    MUSICAL_STATE_ERROR_SCRIPT,
};

static const VecFx32 sHallPosition = { FX32_CONST(232), 0, FX32_CONST(200) };
// MWCC lays these two out in the reverse of their definitions
static const VecFx32 sHallOnlinePosition = { FX32_CONST(168), 0, FX32_CONST(200) };
static const VecFx32 sDressingRoomPosition = { FX32_CONST(136), 0, FX32_CONST(200) };

// The total points from which a number of the program's prize slots is drawn, from 10 slots down
static const u16 sGiftCountPoints[10] = { 12000, 8000, 5500, 3500, 2000, 1000, 500, 250, 100, 0 };

// The props each program can give
// clang-format off
static const u8 sProgramGiftProps[7][40] = {
    {0x19, 0x1a, 0x4b, 0x21, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x30, 0x31, 0x32, 0x3c, 0x40, 0x46, 0x47, 0x48, 0x51,
     0x53, 0x55, 0x5e, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x08, 0x0d, 0x0e, 0x12, 0x24, 0x25, 0x10, 0x11, 0x14, 0x15, 0x20},
    {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x09, 0x0a, 0x0b, 0x0c, 0x0f, 0x13, 0x16, 0x1b, 0x1c, 0x1f, 0x2f, 0x49,
     0x4a, 0x17, 0x4f, 0x61, 0x19, 0x1a, 0x2d, 0x21, 0x27, 0x28, 0x08, 0x0d, 0x0e, 0x12, 0x24, 0x25, 0x10, 0x11, 0x14, 0x15},
    {0x08, 0x0d, 0x0e, 0x12, 0x24, 0x25, 0x26, 0x38, 0x39, 0x3a, 0x3b, 0x3d, 0x3e, 0x3f, 0x41, 0x42, 0x44, 0x45, 0x4d, 0x4e,
     0x5b, 0x19, 0x1a, 0x2d, 0x21, 0x27, 0x28, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x10, 0x11, 0x14, 0x15, 0x17, 0x1d, 0x1e},
    {0x10, 0x11, 0x14, 0x15, 0x20, 0x1d, 0x1e, 0x22, 0x23, 0x2e, 0x33, 0x34, 0x35, 0x36, 0x4c, 0x50, 0x56, 0x57, 0x58, 0x59,
     0x5a, 0x5c, 0x5d, 0x19, 0x1a, 0x2d, 0x21, 0x27, 0x28, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x08, 0x0d, 0x0e, 0x12, 0x45},
    {0x19, 0x1a, 0x2d, 0x21, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x09, 0x08, 0x0d,
     0x0e, 0x12, 0x24, 0x25, 0x26, 0x38, 0x39, 0x10, 0x11, 0x14, 0x15, 0x20, 0x1d, 0x1e, 0x22, 0x23, 0x4b, 0x2f, 0x4d, 0x58},
    {0x2c, 0x2d, 0x30, 0x31, 0x32, 0x3c, 0x40, 0x46, 0x47, 0x0a, 0x0b, 0x0c, 0x0f, 0x13, 0x16, 0x1b, 0x1c, 0x1f, 0x3a, 0x3b,
     0x3d, 0x3e, 0x3f, 0x41, 0x42, 0x44, 0x45, 0x2e, 0x33, 0x34, 0x35, 0x36, 0x4c, 0x50, 0x56, 0x57, 0x51, 0x49, 0x4e, 0x5a},
    {0x21, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x31, 0x32, 0x3c, 0x47, 0x48, 0x0b, 0x2f, 0x49, 0x4a, 0x1f, 0x4f, 0x61,
     0x25, 0x39, 0x3b, 0x3d, 0x3e, 0x3f, 0x42, 0x45, 0x4d, 0x4e, 0x5b, 0x23, 0x2e, 0x33, 0x34, 0x35, 0x4c, 0x58, 0x59, 0x5a},
};

// clang-format on

GameEvent *MusicalEvent_Create(GameSystem *gsys, GameData *gameData, u8 slot, BOOL online, MusicalCommWork *comm) {
    GameEvent *event;
    MusicalEventWork *work;
    StringBuf *name;
    u16 shots;
    u8 i;
    u8 j;
    u8 other;
    u8 temp;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_TAIL(HEAPID_MUSICAL_EVENT), 0x42000);
    event = GameEvent_Create(gsys, NULL, MusicalEvent_Callback, sizeof(MusicalEventWork));
    work = GameEvent_GetData(event);
    work->gsys = gsys;
    work->gameData = gameData;
    work->online = online;
    work->save = GameData_GetSaveControl(gameData);
    work->gameComm = GSYS_GetGameCommSystem(gsys);
    work->commWork = comm;
    work->commWork->event = work;
    work->comm = comm->comm;
    work->error = FALSE;
    work->program = NULL;
    name = GFL_StringBufCreate(11, HEAPID_GAME_EVENT);
    work->pkm = PokemonParty_GetPkm(GameData_GetParty(work->gameData), slot);
    PokemonParty_GetParam(work->pkm, PKM_PARAM_NICKNAME, name);
    GameBeacon_BroadcastMusical(name);
    GFL_StringBufFree(name);
    work->dressUp = NULL;
    work->stage = NULL;
    work->shot = NULL;
    work->musicalSave = getMusicalInfoBlkAddress(gameData);
    work->ov210 = MusicalSystem_InitProgramData(HEAPID_GAME_EVENT);
    if (work->online == FALSE || MusicalComm_IsParent(work->commWork->comm) == TRUE) {
        MusicalSystem_LoadProgramData(work->ov210, work->save, work->gameData,
                                      MusicalSave_GetProgram(work->musicalSave), HEAPID_MUSICAL_EVENT);
    }
    if (work->online == TRUE) {
        work->state = MUSICAL_STATE_WAIT_PLAYERS;
        work->subState = 0;
        MusicalComm_SetUp(work->comm, GetGameDataPlayerInfo(work->gameData), PokemonParty_GetBoxPkm(work->pkm),
                          work->gameComm, work->ov210, HEAPID_GAME_EVENT);
    } else {
        shots = MusicalSave_GetTotalPoints(work->musicalSave);
        for (i = 0; i < 4; i++) {
            work->order[i] = i;
        }
        for (j = 0; j < 10; j++) {
            for (i = 0; i < 4; i++) {
                other = GFL_RandomLCAlt(4);
                temp = work->order[i];
                work->order[i] = work->order[other];
                work->order[other] = temp;
            }
        }
        work->playerPosition = work->order[0];
        work->program = MusicalProgram_Create(HEAPID_GAME_EVENT, work->ov210, shots);
        work->state = MUSICAL_STATE_WARP_TO_DRESSING_ROOM;
        work->subState = 0;
    }
    return event;
}

static GameEventReturnCode MusicalEvent_Callback(GameEvent *event, u32 *state, void *data) {
    MusicalEventWork *work = data;

    MusicalEvent_CheckNetError(work);
    switch (work->state) {
    case MUSICAL_STATE_WAIT_PLAYERS:
        if (MusicalComm_AreAllInfoReceived(work->commWork->comm) == TRUE) {
            u32 program = 0;
            u32 cpus = 0;
            u8 i;
            RivalDataSave *rivals;

            if (MusicalComm_IsParent(work->commWork->comm) == TRUE) {
                work->program = MusicalProgram_Create(HEAPID_GAME_EVENT, work->ov210,
                                                      MusicalSave_GetTotalPoints(work->musicalSave));
                program = MusicalProgram_PackPoints(work->program);
                cpus = MusicalProgram_PackNpcs(work->program);
            }
            MusicalComm_BeginDataTiming(work->commWork->comm, program, cpus);
            work->state = MUSICAL_STATE_WAIT_PROGRAM;
            rivals = getHollow_RivalData(work->save);
            for (i = 0; i < 4; i++) {
                if (MusicalComm_GetSelfPosition(work->commWork->comm) !=
                    MusicalComm_GetPlayerPosition(work->commWork->comm, i)) {
                    PlayerInfo *info = MusicalComm_GetPlayerInfo(work->commWork->comm, i);

                    if (info != NULL) {
                        Misc_AddMetTrainer(rivals, getIDAsUInt(info));
                    }
                }
            }
        } else if (work->error == TRUE) {
            work->state = MUSICAL_STATE_ERROR;
        }
        break;
    case MUSICAL_STATE_WAIT_PROGRAM:
        if (MusicalComm_IsProgramReceived(work->commWork->comm) == TRUE) {
            u8 i;

            work->state = MUSICAL_STATE_WARP_TO_DRESSING_ROOM;
            for (i = 0; i < 4; i++) {
                work->order[i] = MusicalComm_GetPlayerPosition(work->commWork->comm, i);
            }
            work->playerPosition = MusicalComm_GetSelfPosition(work->commWork->comm);
            MusicalEvent_SetReceivedProgram(work);
        } else if (work->error == TRUE) {
            work->state = MUSICAL_STATE_ERROR;
        }
        break;
    case MUSICAL_STATE_WARP_TO_DRESSING_ROOM:
        MusicalEvent_WarpToDressingRoom(event, work);
        work->state = MUSICAL_STATE_DRESSING_ROOM_SCRIPT;
        break;
    case MUSICAL_STATE_DRESSING_ROOM_SCRIPT:
        MusicalEvent_InitPokemon(work);
        MusicalEvent_CallScript(event, work, 3);
        work->state = MUSICAL_STATE_LEAVE_FOR_DRESS_UP;
        break;
    case MUSICAL_STATE_LEAVE_FOR_DRESS_UP:
        if (work->error == TRUE && work->subState == 0) {
            work->state = MUSICAL_STATE_ERROR;
        } else if (MusicalEvent_LeaveField(event, work) == TRUE) {
            work->subState = 0;
            work->state = MUSICAL_STATE_BEFORE_DRESS_UP;
        }
        break;
    case MUSICAL_STATE_BEFORE_DRESS_UP:
        work->state = MUSICAL_STATE_DRESS_UP;
        break;
    case MUSICAL_STATE_DRESS_UP:
        MusicalEvent_CreateDressUpParam(work);
        GSYS_QueueProc(work->gsys, OVERLAY_NONE, &MUSICAL_DRESS_UP_PROC_FUNCTIONS, work->dressUp);
        work->state = MUSICAL_STATE_WAIT_DRESS_UP;
        break;
    case MUSICAL_STATE_WAIT_DRESS_UP:
        if (GSYS_GetProcManagerState(work->gsys) == FALSE) {
            MusicalEvent_SendPokemon(work);
            work->state = MUSICAL_STATE_RETURN_AFTER_DRESS_UP;
        }
        break;
    case MUSICAL_STATE_RETURN_AFTER_DRESS_UP:
        if (MusicalEvent_ReturnToField(event, work) == TRUE) {
            work->subState = 0;
            work->state = MUSICAL_STATE_STAGE_SCRIPT;
            if (work->error == TRUE) {
                work->state = MUSICAL_STATE_ERROR;
            }
        }
        break;
    case MUSICAL_STATE_STAGE_SCRIPT:
        MusicalEvent_CallScript(event, work, 4);
        work->state = MUSICAL_STATE_LEAVE_FOR_STAGE;
        break;
    case MUSICAL_STATE_LEAVE_FOR_STAGE:
        if (work->error == TRUE && work->subState == 0) {
            work->state = MUSICAL_STATE_ERROR;
        } else if (MusicalEvent_LeaveField(event, work) == TRUE) {
            work->subState = 0;
            work->state = MUSICAL_STATE_STAGE;
        }
        break;
    case MUSICAL_STATE_STAGE:
        if (work->error == TRUE) {
            work->state = MUSICAL_STATE_ERROR_RETURN_TO_FIELD;
        } else {
            MusicalEvent_CreateStageParam(work);
            GSYS_QueueProc(work->gsys, OVERLAY_NONE, &MUSICAL_STAGE_PROC_FUNCTIONS, work->stage);
            work->state = MUSICAL_STATE_WAIT_STAGE;
        }
        break;
    case MUSICAL_STATE_WAIT_STAGE:
        if (GSYS_GetProcManagerState(work->gsys) == FALSE) {
            MusicalEvent_AddLikedPropPoints(work);
            work->state = MUSICAL_STATE_SHOT;
            if (work->error == TRUE) {
                work->state = MUSICAL_STATE_ERROR_RETURN_TO_FIELD;
            }
        }
        break;
    case MUSICAL_STATE_SHOT:
        MusicalEvent_TakeShot(work);
        GSYS_QueueProc(work->gsys, OVERLAY_ID(209), &MUSICAL_SHOT_PROC_FUNCTIONS, work->shot);
        work->state = MUSICAL_STATE_WAIT_SHOT;
        break;
    case MUSICAL_STATE_WAIT_SHOT:
        if (GSYS_GetProcManagerState(work->gsys) == FALSE) {
            work->state = MUSICAL_STATE_RETURN_AFTER_SHOT;
            if (work->error == TRUE) {
                work->state = MUSICAL_STATE_ERROR_RETURN_TO_FIELD;
            }
        }
        break;
    case MUSICAL_STATE_RETURN_AFTER_SHOT:
        if (MusicalEvent_ReturnToField(event, work) == TRUE) {
            work->subState = 0;
            work->state = MUSICAL_STATE_SHOW_END_SCRIPT;
            MusicalEvent_DrawAudienceGifts(work);
            MusicalEvent_RecordShow(work);
        }
        break;
    case MUSICAL_STATE_SHOW_END_SCRIPT:
        MusicalEvent_CallScript(event, work, 5);
        work->state = MUSICAL_STATE_WARP_TO_HALL;
        break;
    case MUSICAL_STATE_WARP_TO_HALL:
        if (work->error == TRUE) {
            work->state = MUSICAL_STATE_ERROR;
        } else {
            MusicalEvent_Release(work);
            MusicalEvent_WarpToHall(event, work);
            work->state = MUSICAL_STATE_HALL_SCRIPT;
        }
        break;
    case MUSICAL_STATE_HALL_SCRIPT:
        MusicalEvent_CallScript(event, work, 10454);
        work->state = MUSICAL_STATE_END;
        break;
    case MUSICAL_STATE_END:
        GFL_HeapDumpOnFailure(HEAPID_GAME_EVENT);
        GFL_HeapDelete(HEAPID_MUSICAL_EVENT);
        return GAMEEVENT_DONE;
    case MUSICAL_STATE_ERROR_RETURN_TO_FIELD:
        if (MusicalEvent_ReturnToField(event, work) == TRUE) {
            work->state = MUSICAL_STATE_ERROR;
        }
        break;
    case MUSICAL_STATE_ERROR:
        GFL_NetErrorMarkShown();
        work->state = MUSICAL_STATE_ERROR_WARP_TO_HALL;
        break;
    case MUSICAL_STATE_ERROR_WARP_TO_HALL:
        MusicalEvent_Release(work);
        MusicalEvent_WarpToHall(event, work);
        work->state = MUSICAL_STATE_ERROR_WAIT;
        break;
    case MUSICAL_STATE_ERROR_WAIT:
        work->state = MUSICAL_STATE_ERROR_SCRIPT;
        break;
    case MUSICAL_STATE_ERROR_SCRIPT:
        MusicalEvent_CallScript(event, work, 10455);
        work->state = MUSICAL_STATE_END;
        break;
    }
    return GAMEEVENT_CONTINUE;
}

static void MusicalEvent_InitPokemon(MusicalEventWork *work) {
    work->pokemon = MusicalSystem_InitPokemonFromPkm(work->pkm, HEAPID_GAME_EVENT);
    if (work->online) {
        MusicalComm_IsParent(work->commWork->comm);
        MusicalComm_BeginProgramTiming(work->commWork->comm);
    }
}

static void MusicalEvent_Release(MusicalEventWork *work) {
    if (work->dressUp != NULL) {
        MusicalDressUpParam_Free(work->dressUp);
    }
    if (work->stage != NULL) {
        MusicalStageParam_Free(work->stage);
    }
    if (work->shot != NULL) {
        GFL_HeapFree(work->shot->shot);
        GFL_HeapFree(work->shot);
    }
    if (work->ov210 != NULL) {
        MusicalSystem_FreeProgramData(work->ov210);
    }
    if (work->pokemon != NULL) {
        GFL_HeapFree(work->pokemon);
    }
    if (work->program != NULL) {
        MusicalProgram_Free(work->program);
    }
    work->commWork->event = NULL;
}

static void MusicalEvent_CreateDressUpParam(MusicalEventWork *work) {
    work->dressUp = MusicalDressUpParam_Create(HEAPID_GAME_EVENT, work->pokemon, work->save);
    work->dressUp->comm = work->comm;
}

static void MusicalEvent_SendPokemon(MusicalEventWork *work) {
    if (work->online == TRUE) {
        MusicalComm_BeginSendPokemon(work->comm, work->pokemon);
    }
}

static void MusicalEvent_CreateStageParam(MusicalEventWork *work) {
    u8 i;
    u8 cpu;
    MusicalPokemon *pokemon;

    work->stage = MusicalStageParam_Create(HEAPID_GAME_EVENT, work->comm);
    if (work->online == FALSE) {
        for (i = 0; i < 4; i++) {
            if (i == 0) {
                MusicalStageParam_SetPlayerPokemon(work->stage, work->order[i], work->pokemon);
            } else {
                MusicalProgram_PutNpcOnStage(work->program, work->stage, work->order[i], i - 1, HEAPID_GAME_EVENT);
            }
        }
    } else {
        cpu = 0;
        for (i = 0; i < 4; i++) {
            pokemon = MusicalComm_GetPokemonByPosition(work->comm, work->order[i]);
            if (pokemon != NULL) {
                MusicalStageParam_SetCommPokemon(work->stage, work->order[i], pokemon);
            } else {
                MusicalProgram_PutNpcOnStage(work->program, work->stage, work->order[i], cpu, HEAPID_GAME_EVENT);
                cpu++;
            }
        }
    }
    work->stage->ov210 = work->ov210;
    work->stage->program = work->program;
    MusicalProgram_CalculationPoints(HEAPID_GAME_EVENT, work->program, work->stage);
}

// Adds the points of the props the audience liked
static void MusicalEvent_AddLikedPropPoints(MusicalEventWork *work) {
    u8 i;
    u8 j;
    u8 slot;
    u8 kind;
    MusicalPokemon *pokemon;
    void *items;

    if (work->online == TRUE) {
        for (i = 0; i < 4; i++) {
            pokemon = work->stage->pokes[i];
            for (j = 0; j < 2; j++) {
                slot = MusicalComm_GetPlayerEquip(work->comm, i, j);
                if (slot != MUSICAL_COMM_EQUIP_RESULT_NONE) {
                    pokemon->likedEquips[slot] = TRUE;
                }
            }
        }
    }
    items = MusicalItemData_Init(HEAPID_GAME_EVENT);
    for (i = 0; i < 4; i++) {
        pokemon = work->stage->pokes[i];
        for (j = 0; j < 9; j++) {
            if (pokemon->likedEquips[j] == TRUE) {
                kind = MusicalItemData_GetKind(items, pokemon->equips[j].itemId);
                pokemon->points += MusicalProgram_GetPropPoints(work->program, kind);
            }
        }
    }
    MusicalItemData_Free(items);
}

// Takes the photo of the finale
static void MusicalEvent_TakeShot(MusicalEventWork *work) {
    RTCDate date;
    u8 points[4];
    MusicalShot *shot;
    StringBuf *str;
    MessageData *messageData;
    u32 messageId;
    PlayerInfo *info;
    MusicalPokemon *pokemon;
    u8 max = 0;
    u8 value;
    u8 i;
    u8 j;
    u8 pos;
    u8 temp;
    u8 rank;
    u8 slot;

    work->shot = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(MusicalShotParam), FALSE, "musical_event.c", 798);
    work->shot->shot = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(MusicalShot), TRUE, "musical_event.c", 799);
    work->shot->loadComm = FALSE;
    work->shot->loadData = FALSE;
    work->shot->comm = work->comm;
    shot = work->shot->shot;
    RTC_GetCachedDate(&date);
    shot->programId = MusicalProgram_GetBaseProgramId(work->program);
    shot->year = date.year;
    shot->month = date.month;
    shot->day = date.day;
    str = MusicalEvent_GetProgramTitle(work, HEAPID_GAME_EVENT);
    GFL_StringBufStoreString(str, shot->title, 0x25);
    GFL_StringBufFree(str);
    shot->unk029 = 0;
    shot->unk1AE = 23;
    shot->unk1AF = 1;
    shot->player = work->playerPosition;
    for (i = 0; i < 4; i++) {
        value = work->stage->pokes[i]->points;
        if (max < value) {
            max = value;
            shot->tops = 0;
        }
        if (max == value) {
            shot->tops += 1 << i;
        }
    }
    for (pos = 0; pos < 4; pos++) {
        info = NULL;
        pokemon = work->stage->pokes[pos];
        shot->pokes[pos].species = pokemon->species;
        shot->pokes[pos].sex = pokemon->sex;
        shot->pokes[pos].rare = pokemon->rare;
        shot->pokes[pos].form = pokemon->form;
        shot->pokes[pos].personality = pokemon->personality;
        if (pos == work->playerPosition) {
            info = GetGameDataPlayerInfo(work->gameData);
        } else if (work->online == TRUE) {
            info = MusicalComm_GetPlayerInfo(work->comm, MusicalEvent_GetEntryIndex(work, pos));
        }
        if (info != NULL) {
            MI_CpuCopy8(info, shot->pokes[pos].name, sizeof(shot->pokes[pos].name));
        } else {
            messageId = MusicalProgram_GetNpcNameMessage(
                work->program, MusicalEvent_GetNpcIndex(work, MusicalEvent_GetEntryIndex(work, pos)));
            messageData =
                GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MUSICAL_NPC_NAMES, HEAPID_GAME_EVENT);
            str = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
            GFL_StringBufStoreString(str, shot->pokes[pos].name, 8);
            GFL_StringBufFree(str);
            GFL_MessageDataFree(messageData);
        }
        for (j = 0; j < 8; j++) {
            shot->pokes[pos].equips[j].itemId = MUSICAL_ITEM_NONE;
            shot->pokes[pos].equips[j].rotation = 0;
            shot->pokes[pos].equips[j].pos = MUSICAL_SAVED_EQUIP_NONE;
        }
        for (j = 0; j < 9; j++) {
            if (pokemon->equips[j].itemId != MUSICAL_ITEM_NONE) {
                slot = pokemon->equips[j].slot;
                shot->pokes[pos].equips[slot].itemId = pokemon->equips[j].itemId;
                shot->pokes[pos].equips[slot].rotation = pokemon->equips[j].rotation;
                shot->pokes[pos].equips[slot].pos = j;
            }
        }
    }
    work->shot->askSave = TRUE;
    work->shot->save = getAddressOfMusicalDataInfo(GameData_GetSaveControl(GSYS_GetGameData(work->gsys)));
    for (i = 0; i < 4; i++) {
        points[i] = work->stage->pokes[i]->points;
        work->ranking[i] = i;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4 - (i + 1); j++) {
            if (points[j + 1] > points[j]) {
                temp = points[j + 1];
                rank = work->ranking[j + 1];
                points[j + 1] = points[j];
                work->ranking[j + 1] = work->ranking[j];
                points[j] = temp;
                work->ranking[j] = rank;
            }
        }
    }
}

// Records the show in the save
static void MusicalEvent_RecordShow(MusicalEventWork *work) {
    u8 i;
    u8 points;
    u8 topPoints;
    void *items;
    MusicalPokemon *pokemon;
    GameRecords *records;
    u16 zoneId;

    points = MusicalEvent_GetPoints(work, work->playerPosition);
    topPoints = MusicalEvent_GetPoints(work, work->ranking[0]);
    MusicalSave_IncShowCount(work->musicalSave);
    if (points == topPoints && points != 0) {
        MusicalSave_IncWinCount(work->musicalSave);
    }
    MusicalSave_SetLastPoints(work->musicalSave, points);
    MusicalSave_AddTotalPoints(work->musicalSave, points);
    {
        u8 counts[4] = { 0 };

        items = MusicalItemData_Init(HEAPID_GAME_EVENT);
        pokemon = work->stage->pokes[work->playerPosition];
        for (i = 0; i < 9; i++) {
            if (pokemon->equips[i].itemId != MUSICAL_ITEM_NONE) {
                counts[(u8)MusicalItemData_GetKind(items, pokemon->equips[i].itemId)]++;
            }
        }
        for (i = 0; i < 4; i++) {
            MusicalSave_SetPropKindCount(work->musicalSave, i, counts[i]);
        }
    }
    MusicalItemData_Free(items);
    zoneId = GameData_GetPlayerState(work->gameData)->zoneId;
    FriendshipManagerCalculation(work->pkm, FRIENDSHIP_REASON_MUSICAL, zoneId, HEAPID_GAME_EVENT);
    records = GameData_GetRecords(work->gameData);
    if (work->online == FALSE) {
        RecordAddOne(records, 0x72);
        if (points == topPoints && points != 0) {
            RecordAddOne(records, 0x73);
        }
    } else {
        RecordAddOne(records, 0x74);
        if (points == topPoints && points != 0) {
            RecordAddOne(records, 0x75);
        }
    }
    RecordAdd(records, 0x76, points);
}

// Draws the props the show gives away to the audience
static void MusicalEvent_DrawAudienceGifts(MusicalEventWork *work) {
    u8 *props;
    u32 total;
    u8 i;
    u8 count;
    u8 numberProps;
    u8 program;
    u32 winner;
    u8 prop;
    u8 index;
    u8 temp;
    u8 order[10];
    u8 j;
    u16 *otherTotal;
    u32 chance;
    MusicalAudienceGift *entry;

    props = GFL_HeapAllocate(HEAPID_GAME_EVENT, 40, TRUE, "musical_event.c", 1041);
    total = 0;
    for (i = 0; i < 10; i++) {
        entry = MusicalSave_GetAudienceGift(work->musicalSave, i);
        entry->topKind = MUSICAL_PROP_KIND_NONE;
        entry->hasProp = 0;
        entry->prop = 0;
    }
    if (work->online == FALSE) {
        total = MusicalSave_GetTotalPoints(work->musicalSave) + MusicalEvent_GetPoints(work, work->playerPosition);
    } else {
        for (i = 0; i < 4; i++) {
            otherTotal = MusicalComm_GetPlayerMusicalId(work->comm, MusicalEvent_GetEntryIndex(work, i));
            if (MusicalComm_GetPokemonByPosition(work->comm, i) != NULL) {
                total += *otherTotal;
                total += MusicalEvent_GetPoints(work, i);
            }
        }
    }
    for (i = 0; i < 10; i++) {
        if (sGiftCountPoints[i] <= total) {
            count = 10 - i;
            break;
        }
    }
    program = MusicalProgram_GetPropList(work->program);
    if (program < 7) {
        numberProps = 0;
        for (i = 0; i < 40; i++) {
            prop = sProgramGiftProps[program][i];
            if (MusicalSave_HasProp(work->musicalSave, prop) == FALSE) {
                props[numberProps] = prop;
                numberProps++;
            }
        }
    }
    winner = MusicalProgram_GetTopKind(work->program);
    for (i = 0; i < 10; i++) {
        order[i] = i;
    }
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 10; j++) {
            index = GFL_RandomLCAlt(10);
            temp = order[j];
            order[j] = order[index];
            order[index] = temp;
        }
    }
    for (i = 0; i < count; i++) {
        entry = MusicalSave_GetAudienceGift(work->musicalSave, order[i]);
        chance = MusicalEvent_GetPoints(work, work->playerPosition);
        entry->topKind = winner;
        if ((u8)GFL_RandomLCAlt(100) < chance && numberProps != 0) {
            index = GFL_RandomLCAlt(numberProps);
            entry->hasProp = 1;
            entry->prop = props[index];
            for (; index < numberProps - 1; index++) {
                props[index] = props[index + 1];
            }
            numberProps--;
        }
    }
    GFL_HeapFree(props);
}

// MusicalEvent_ReturnToField's steps: the field's BGM popped back, the field opened, a frame, the BGM's pops waited
// for, and the end
enum {
    MUSICAL_RETURN_STEP_POP_BGM,
    MUSICAL_RETURN_STEP_OPEN_FIELD,
    MUSICAL_RETURN_STEP_WAIT,
    MUSICAL_RETURN_STEP_WAIT_BGM,
    MUSICAL_RETURN_STEP_END,
};

// Goes back to the field
static BOOL MusicalEvent_ReturnToField(GameEvent *event, MusicalEventWork *work) {
    GameData_GetFieldSoundSystem(GSYS_GetGameData(work->gsys));
    switch (work->subState) {
    case MUSICAL_RETURN_STEP_POP_BGM:
        GameEvent_ChainNext(event, EventBGMPop_CreateEx(work->gsys, 0, 60));
        work->subState++;
        break;
    case MUSICAL_RETURN_STEP_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(work->gsys));
        work->subState++;
        break;
    case MUSICAL_RETURN_STEP_WAIT:
        work->subState++;
        break;
    case MUSICAL_RETURN_STEP_WAIT_BGM:
        GameEvent_ChainNext(event, EventBGMFadeWait_Create(work->gsys));
        work->subState++;
        break;
    case MUSICAL_RETURN_STEP_END:
        return TRUE;
    }
    return FALSE;
}

// MusicalEvent_LeaveField's steps: a frame, the BGM pushed, the field closed, its sound waited for, and the end
enum {
    MUSICAL_LEAVE_STEP_START,
    MUSICAL_LEAVE_STEP_PUSH_BGM,
    MUSICAL_LEAVE_STEP_CLOSE_FIELD,
    MUSICAL_LEAVE_STEP_WAIT_SOUND,
    MUSICAL_LEAVE_STEP_END,
};

// Leaves the field
static BOOL MusicalEvent_LeaveField(GameEvent *event, MusicalEventWork *work) {
    Field *field;

    GameData_GetFieldSoundSystem(GSYS_GetGameData(work->gsys));
    field = GSYS_GetField(work->gsys);
    switch (work->subState) {
    case MUSICAL_LEAVE_STEP_START:
        work->subState++;
        break;
    case MUSICAL_LEAVE_STEP_PUSH_BGM:
        GameEvent_ChainNext(event, EventBGMPushWait_Create(work->gsys, 30));
        work->subState++;
        break;
    case MUSICAL_LEAVE_STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(work->gsys, field));
        work->subState++;
        break;
    case MUSICAL_LEAVE_STEP_WAIT_SOUND:
        GameEvent_ChainNext(event, EventWaitFieldSound_Create(work->gsys));
        work->subState++;
        break;
    case MUSICAL_LEAVE_STEP_END:
        return TRUE;
    }
    return FALSE;
}

// Warps to the dressing room, to the player's place in it
static void MusicalEvent_WarpToDressingRoom(GameEvent *event, MusicalEventWork *work) {
    Field *field = GSYS_GetField(work->gsys);
    VecFx32 pos = sDressingRoomPosition;

    pos.x += work->playerPosition * FX32_CONST(32);
    GameEvent_ChainNext(event, EventMapChange_CreateGridDefault(work->gsys, field, ZONE_MUSICAL_THEATER_2, &pos, 0));
}

// Warps back to the musical hall
static void MusicalEvent_WarpToHall(GameEvent *event, MusicalEventWork *work) {
    Field *field = GSYS_GetField(work->gsys);
    VecFx32 pos = sHallPosition;
    VecFx32 onlinePosition = sHallOnlinePosition;
    GameEvent *next;

    if (work->online == TRUE) {
        next = EventMapChange_CreateGridDefault(work->gsys, field, ZONE_MUSICAL_THEATER, &onlinePosition, 1);
    } else {
        next = EventMapChange_CreateGridDefault(work->gsys, field, ZONE_MUSICAL_THEATER, &pos, 1);
    }
    GameEvent_ChainNext(event, next);
}

static void MusicalEvent_CallScript(GameEvent *event, MusicalEventWork *work, u16 scriptId) {
    GameEvent *script = EventScriptCall_Create(work->gsys, scriptId, NULL, HEAPID_FIELD_MAP);

    EventScriptCall_GetWork(script);
    GameEvent_ChainNext(event, script);
}

// The number of performers of the program before an entry
static u8 MusicalEvent_GetNpcIndex(MusicalEventWork *work, u8 pos) {
    u8 i;
    u8 count = 0;

    for (i = 0; i < pos; i++) {
        if (work->comm == NULL) {
            if (i != 0) {
                count++;
            }
        } else if (MusicalComm_GetPlayerInfo(work->comm, i) == NULL) {
            count++;
        }
    }
    return count;
}

static u32 MusicalEvent_GetPlayerTrainerClass(PlayerInfo *info) {
    u8 version = PlayerInfo_GetVersion(info);
    u32 gender = getTrainerGender(info);

    if (version == VERSION_WHITE2 || version == VERSION_BLACK2) {
        if (gender == 0) {
            return 0xe7;
        }
        return 0xf0;
    }
    if (gender == 0) {
        return 1;
    }
    return 4;
}

u8 MusicalEvent_GetPlayerPosition(MusicalEventWork *work) {
    return work->playerPosition;
}

u8 MusicalEvent_GetEntryIndex(MusicalEventWork *work, u8 pos) {
    u8 i;

    for (i = 0; i < 4; i++) {
        if (pos == work->order[i]) {
            return i;
        }
    }
    return 0;
}

u8 MusicalEvent_GetTopPropKind(MusicalEventWork *work) {
    return MusicalProgram_GetTopKind(work->program);
}

StringBuf *MusicalEvent_GetProgramTitle(MusicalEventWork *work, HeapID heapId) {
    MessageData *messageData = GFL_MessageDataCreateFromHandle(work->ov210->messageArc, heapId);
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageData, 0);

    GFL_MessageDataFree(messageData);
    return str;
}

u8 MusicalEvent_GetPoints(MusicalEventWork *work, u8 pos) {
    u16 points = work->stage->pokes[pos]->points;

    if (points < 0x100) {
        return points;
    }
    return 0xff;
}

u16 MusicalEvent_GetMaxPoints(MusicalEventWork *work) {
    u16 max = 0;
    u8 i;

    for (i = 0; i < 4; i++) {
        if (max < work->stage->pokes[i]->points) {
            max = work->stage->pokes[i]->points;
        }
    }
    return max;
}

u16 MusicalEvent_GetMinPoints(MusicalEventWork *work) {
    u16 min = 0xff;
    u8 i;

    for (i = 0; i < 4; i++) {
        if (min > work->stage->pokes[i]->points) {
            min = work->stage->pokes[i]->points;
        }
    }
    return min;
}

u8 MusicalEvent_GetPositionAtRank(MusicalEventWork *work, u8 rank) {
    return work->ranking[rank];
}

u8 MusicalEvent_GetBestPropKind(MusicalEventWork *work, u8 pos) {
    u8 best;
    u8 i;
    u8 max;
    BOOL tie;
    MusicalPokemon *pokemon;

    max = 0;
    best = 0;
    tie = FALSE;
    i = 0;
    pokemon = work->stage->pokes[pos];

    while (i < 4) {
        if (max < pokemon->kindPoints[i]) {
            tie = FALSE;
            best = i;
            max = pokemon->kindPoints[i];
        } else if (max == pokemon->kindPoints[i]) {
            tie = TRUE;
        }
        i++;
    }
    if (tie == TRUE) {
        best = MUSICAL_PROP_KIND_NONE;
    }
    return best;
}

u8 MusicalEvent_GetOwnerTrainerClass(MusicalEventWork *work, u8 pos) {
    u8 index = MusicalEvent_GetEntryIndex(work, pos);
    PlayerInfo *info;

    if (pos == work->playerPosition) {
        return 0;
    }
    if (work->online == TRUE) {
        info = MusicalComm_GetPlayerInfo(work->comm, index);
        if (info != NULL) {
            return MusicalEvent_GetPlayerTrainerClass(info);
        }
    }
    return MusicalProgram_GetNpcTrainerClass(work->program, MusicalEvent_GetNpcIndex(work, index));
}

void MusicalEvent_WordSetOwnerName(MusicalEventWork *work, u8 pos, WordSet *wordSet, u32 wordIndex) {
    BOOL done = FALSE;
    u8 index = MusicalEvent_GetEntryIndex(work, pos);
    PlayerInfo *info;
    u32 messageId;
    MessageData *messageData;
    StringBuf *name;

    if (pos == work->playerPosition) {
        copyVarForText(wordSet, wordIndex, GetGameDataPlayerInfo(work->gameData));
        done = TRUE;
    } else if (work->online == TRUE) {
        info = MusicalComm_GetPlayerInfo(work->comm, index);
        if (info != NULL) {
            copyVarForText(wordSet, wordIndex, info);
            done = TRUE;
        }
    }
    if (!done) {
        messageId = MusicalProgram_GetNpcNameMessage(work->program, MusicalEvent_GetNpcIndex(work, index));
        messageData =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MUSICAL_NPC_NAMES, HEAPID_GAME_EVENT);
        name = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
        GFL_WordSetSetStringBuffer(wordSet, wordIndex, name, 0, 1, 2);
        GFL_StringBufFree(name);
        GFL_MessageDataFree(messageData);
    }
}

void MusicalEvent_WordSetPokemonName(MusicalEventWork *work, u8 pos, WordSet *wordSet, u32 wordIndex) {
    BOOL done = FALSE;
    u8 index = MusicalEvent_GetEntryIndex(work, pos);
    BoxPkm *pkm;
    u32 messageId;
    MessageData *messageData;
    StringBuf *name;

    if (pos == work->playerPosition) {
        GetGameDataPlayerInfo(work->gameData);
        loadPokemonNicknameToStringBuffer(wordSet, wordIndex, work->pkm);
        done = TRUE;
    } else if (work->online == TRUE) {
        pkm = MusicalComm_GetPlayerPkm(work->comm, index);
        if (pkm != NULL) {
            loadBoxPokemonNameToStringBuffer(wordSet, wordIndex, pkm);
            done = TRUE;
        }
    }
    if (!done) {
        messageId = MusicalProgram_GetNpcNameMessage(work->program, MusicalEvent_GetNpcIndex(work, index));
        messageData =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MUSICAL_EVENT, HEAPID_GAME_EVENT);
        name = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
        GFL_WordSetSetStringBuffer(wordSet, wordIndex, name, 0, 1, 2);
        GFL_StringBufFree(name);
        GFL_MessageDataFree(messageData);
    }
}

static void MusicalEvent_SetReceivedProgram(MusicalEventWork *work) {
    u32 program = MusicalComm_GetProgramPoints(work->comm);
    u32 cpus = MusicalComm_GetProgramNpcs(work->comm);

    if (work->program == NULL) {
        work->program = MusicalProgram_Create(HEAPID_GAME_EVENT, work->ov210, 0);
    }
    MusicalProgram_UnpackPoints(work->program, program);
    MusicalProgram_UnpackNpcs(work->program, cpus);
}

void MusicalEvent_CheckNetError(MusicalEventWork *work) {
    if (work->online == TRUE && GFL_NetErrorCheck() && work->error == FALSE) {
        work->error = TRUE;
    }
}

BOOL MusicalEvent_IsNetError(MusicalEventWork *work) {
    return work->error;
}
