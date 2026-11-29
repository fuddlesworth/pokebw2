#include "types.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/obj_codes.h"
#include "constants/text_banks.h"
#include "constants/trainer_classes.h"
#include "field/script/script.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pokestar/pokestar_event_pokestar.h"
#include "pokestar/pokestar_system.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_pokestar.h"
#include "system/ui/ui_word_set.h"

// The script plugin of Pokéstar Studios (plugin 10), commands from 1000

#define POKESTAR_MESSAGE_FILE TEXT_BANK_POKEWOOD_LINES

enum {
    POKESTAR_MOVIE_FIELD_DIRECTOR = 0,
    POKESTAR_MOVIE_FIELD_MALE_FILM_TRAINER_CLASS = 1,
    POKESTAR_MOVIE_FIELD_FEMALE_FILM_TRAINER_CLASS = 2,
    POKESTAR_MOVIE_FIELD_SCORE_MULTIPLIER = 3,
};

enum {
    POKESTAR_UNLOCK_NOTICE_STANDARD = 0,
    POKESTAR_UNLOCK_NOTICE_EVENT_FLAG = 1,
    POKESTAR_UNLOCK_NOTICE_MIN_GRADE = 2,
    POKESTAR_UNLOCK_NOTICE_HIGH_SCORE = 3,
    POKESTAR_UNLOCK_NOTICE_ALL_PREVIOUS_HITS = 4,
    POKESTAR_UNLOCK_NOTICE_FIRST_MOVIE_WATCHED = 5,
    POKESTAR_UNLOCK_NOTICE_HIT_AND_EVENT_FLAG = 6,
};

#define POKESTAR_FAN_GIFT_GROUP_NONE 0xff

static u16 Pokestar_GetTrainerObjCode(u16 trainerClass) {
    static const struct {
        u16 trainerClass;
        u16 objCode;
    } sTrainerObjCodes[] = {
        { TRAINER_CLASS_GENTLEMAN, OBJ_CODE_GENTLEMAN },
        { TRAINER_CLASS_SCIENTIST_F_46, OBJ_CODE_SCIENTIST_F_46 },
        { TRAINER_CLASS_SABRINA, OBJ_CODE_256 },
        { TRAINER_CLASS_SCIENTIST_M_52, OBJ_CODE_SCIENTIST_M_52 },
        { TRAINER_CLASS_GUY_IN_SUIT_223, OBJ_CODE_346 },
        { TRAINER_CLASS_MAID, OBJ_CODE_65 },
        { TRAINER_CLASS_BRYCEN, OBJ_CODE_91 },
        { TRAINER_CLASS_ACE_TRAINER_M, OBJ_CODE_ACE_TRAINER_M },
        { TRAINER_CLASS_ACE_TRAINER_F, OBJ_CODE_ACE_TRAINER_F },
        { TRAINER_CLASS_JANITOR, OBJ_CODE_JANITOR },
        { TRAINER_CLASS_CLERK_F, OBJ_CODE_CLERK_F },
        { TRAINER_CLASS_GIRL_IN_SUIT_224, OBJ_CODE_346 },
        { TRAINER_CLASS_PRESCHOOLER_F, OBJ_CODE_PRESCHOOLER_F },
        { TRAINER_CLASS_CLERK_M_67, OBJ_CODE_CLERK_M_67 },
        { TRAINER_CLASS_WORKER_26, OBJ_CODE_WORKER_26 },
    };
    u32 i;

    for (i = 0; i < NELEMS(sTrainerObjCodes); i++) {
        if (trainerClass == sTrainerObjCodes[i].trainerClass) {
            return sTrainerObjCodes[i].objCode;
        }
    }
    return OBJ_CODE_YOUNGSTER;
}

static u16 Pokestar_GetDirectorObjCode(u8 director) {
    static const u16 sDirectorObjCodes[] = { OBJ_CODE_ARTIST, OBJ_CODE_83, OBJ_CODE_25, OBJ_CODE_GENTLEMAN,
                                             OBJ_CODE_303 };

    if (director >= NELEMS(sDirectorObjCodes)) {
        director = 0;
    }
    return sDirectorObjCodes[director];
}

static PokestarMovie *Pokestar_LoadMovie(HeapID heapId, u32 movie) {
    return GFL_ArcSystemReadHeapNew(ARCID_POKEWOOD_MOVIE, movie, heapId);
}

static u16 Pokestar_GetMovieField(u32 movie, u32 field) {
    u16 value = 0;
    PokestarMovie *data = Pokestar_LoadMovie(HEAPID_GAME_EVENT, movie);

    switch (field) {
    case POKESTAR_MOVIE_FIELD_DIRECTOR:
        value = data->director;
        break;
    case POKESTAR_MOVIE_FIELD_MALE_FILM_TRAINER_CLASS:
        value = data->maleFilmTrainerClass;
        break;
    case POKESTAR_MOVIE_FIELD_FEMALE_FILM_TRAINER_CLASS:
        value = data->femaleFilmTrainerClass;
        break;
    case POKESTAR_MOVIE_FIELD_SCORE_MULTIPLIER:
        value = data->scoreMultiplier;
        break;
    }
    GFL_HeapFree(data);
    return value;
}

static PokestarSave *Pokestar_GetSave(FieldScriptEnv *env) {
    return PokestarSave_Get(FieldScriptEnv_GetGameData(env));
}

static PokestarSystem *Pokestar_GetSystem(FieldScriptEnv *env) {
    return *GameData_GetPokestarSystemPtr(FieldScriptEnv_GetGameData(env));
}

static BOOL ScriptCommand_Pokestar_Create(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    PokestarSave *save = PokestarSave_Get(gameData);
    PokestarSystem **sys = GameData_GetPokestarSystemPtr(gameData);

    *sys = PokestarSystem_Create(HEAPID_GAME_EVENT);
    GFL_OvlLoad(OVERLAY_EVENT_POKESTAR);
    EventPokestar_UnlockMovies(save, gameData, 0, 0, 0);
    GFL_OvlUnload(OVERLAY_EVENT_POKESTAR);
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_Free(VM *vm, FieldScriptEnv *env) {
    PokestarSystem **sys = GameData_GetPokestarSystemPtr(FieldScriptEnv_GetGameData(env));

    PokestarSystem_Free(*sys);
    *sys = NULL;
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_Film(VM *vm, FieldScriptEnv *env) {
    PokestarSystem *sys = Pokestar_GetSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u32 args[2];

    args[0] = ScriptReadAny(vm, env);
    args[1] = ScriptReadAny(vm, env);
    PokestarSystem_SetResultVar(sys, ScriptReadVar(vm, env));
    ScriptWork_CallEvent(
        work, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_EVENT_POKESTAR, EventPokestar_CreateFilmEvent, args));
    return TRUE;
}

static BOOL ScriptCommand_Pokestar_SelectCast(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = ScriptWork_GetGameSystem(work);
    u16 *var = ScriptReadVar(vm, env);
    PokestarSystem *sys = Pokestar_GetSystem(env);

    ScriptWork_CallEvent(
        work, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_EVENT_POKESTAR, EventPokestar_CreateCastSelectEvent, sys));
    PokestarSystem_SetResultVar(sys, var);
    return TRUE;
}

static BOOL ScriptCommand_Pokestar_SetUsePlayerCast(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameData *gameData = GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env));
    PokestarSystem *sys = Pokestar_GetSystem(env);

    PokestarSystem_SetUsePlayerCast(sys, ScriptReadAny(vm, env));
    return TRUE;
}

static BOOL ScriptCommand_Pokestar_WatchSlot(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    u32 arg = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);
    PokestarSystem *sys = Pokestar_GetSystem(env);

    ScriptWork_CallEvent(
        work, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_EVENT_POKESTAR, EventPokestar_CreateWatchSlotEvent, &arg));
    PokestarSystem_SetResultVar(sys, var);
    return TRUE;
}

static BOOL ScriptCommand_Pokestar_WatchBlock(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    PokestarSystem *sys = Pokestar_GetSystem(env);

    ScriptWork_CallEvent(
        work, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_EVENT_POKESTAR, EventPokestar_CreateWatchBlockEvent, NULL));
    PokestarSystem_SetResultVar(sys, NULL);
    return TRUE;
}

static BOOL ScriptCommand_Pokestar_PickMovie(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    u16 *var = ScriptReadVar(vm, env);
    PokestarSystem **sys = GameData_GetPokestarSystemPtr(gameData);
    PokestarBookParam *param = PokestarSetup_CreateBookParam(heapId, gsys, var);
    GameEvent *event =
        GameEvent_CreateOverlayDelegate(gsys, OVERLAY_EVENT_POKESTAR, EventPokestar_CreateMoviePickerEvent, param);

    PokestarSetup_FreeBookParam(param);
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

static BOOL ScriptCommand_Pokestar_OpenMenu(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    u16 mode = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);
    PokestarSelectScreenParam *param = PokestarSetup_CreateMenuParam(heapId, gsys, mode, var);
    GameEvent *event =
        GameEvent_CreateOverlayDelegate(gsys, OVERLAY_EVENT_POKESTAR, EventPokestar_CreateMenuEvent, param);

    PokestarSetup_FreeMenuParam(param);
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

// Whether the downloaded movie of a slot loads
static BOOL Pokestar_CheckDownloadedMovie(FieldScriptEnv *env, u32 slot) {
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    BOOL loads = FALSE;

    allocatePokestarBlk(heapId);
    if (Pokestar_LoadDownloadedMovie(save, heapId, slot) == 1 && Pokestar_IsLoadedMovieValid() == TRUE) {
        loads = TRUE;
    }
    freeAndClearPokestarBlk();
    return loads;
}

// How many slots have a downloaded movie that loads
static u32 Pokestar_CountDownloadedMovies(FieldScriptEnv *env) {
    u32 slot;
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    u32 count = 0;

    allocatePokestarBlk(heapId);
    for (slot = 0; slot < 8; slot++) {
        if (Pokestar_LoadDownloadedMovie(save, heapId, slot) == 1 && Pokestar_IsLoadedMovieValid() == TRUE) {
            count++;
        }
    }
    freeAndClearPokestarBlk();
    return count;
}

// A field of the downloaded movie of a slot, and 0 when it doesn't load
static u32 Pokestar_GetDownloadedMovieField(FieldScriptEnv *env, u32 slot, u32 field, u32 fieldArg) {
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    u32 value;

    allocatePokestarBlk(heapId);
    if (Pokestar_LoadDownloadedMovie(save, heapId, slot) == 1) {
        value = Pokestar_GetLoadedMovieField(field, (PartyPkm *)fieldArg);
    } else {
        value = 0;
    }
    freeAndClearPokestarBlk();
    return value;
}

static BOOL ScriptCommand_Pokestar_CheckDownloadedMovie(VM *vm, FieldScriptEnv *env) {
    u16 slot = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);

    *var = Pokestar_CheckDownloadedMovie(env, slot);
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_GetDownloadedMovieResult(VM *vm, FieldScriptEnv *env) {
    u16 slot = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);

    switch (Pokestar_GetDownloadedMovieField(env, slot, POKESTAR_BLOCK_FIELD_ENDING, 0)) {
    case STUDIO_ENDING_FLOP:
    default:
        *var = STUDIO_ENDING_FLOP;
        break;
    case STUDIO_ENDING_HIT:
        *var = STUDIO_ENDING_HIT;
        break;
    case STUDIO_ENDING_STRANGE:
        *var = STUDIO_ENDING_STRANGE;
        break;
    }
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_SetMessageWord(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    u8 index = VM_Read8(vm);
    u16 message = ScriptReadAny(vm, env);
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    u32 messageId = message + 42;
    StringBuf *stringBuffer = ScriptWork_GetAltStringBuf(work);
    MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, POKESTAR_MESSAGE_FILE, heapId);

    if (messageData != NULL) {
        GFL_MessageDataLoadStringBuffer(messageData, messageId, stringBuffer);
        GFL_MessageDataFree(messageData);
    }
    GFL_WordSetSetStringBuffer(wordSet, index, stringBuffer, 2, 1, 2);
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_GetMovieFlag(VM *vm, FieldScriptEnv *env) {
    PokestarSave *save = Pokestar_GetSave(env);
    u16 list = ScriptReadAny(vm, env);
    u16 movie = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);

    *var = PokestarSave_CheckFlag(save, list, movie);
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_SetMovieFlag(VM *vm, FieldScriptEnv *env) {
    PokestarSave *save = Pokestar_GetSave(env);
    u16 list = ScriptReadAny(vm, env);
    u16 movie = ScriptReadAny(vm, env);

    PokestarSave_SetFlag(save, list, movie);
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_CountMovieFlags(VM *vm, FieldScriptEnv *env) {
    PokestarSave *save = Pokestar_GetSave(env);
    u16 list = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);

    *var = PokestarSave_CountFlags(save, list);
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_CountDownloadedMovies(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = Pokestar_CountDownloadedMovies(env);
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_GetNewUnlockKind(VM *vm, FieldScriptEnv *env) {
    PokestarSave *save = Pokestar_GetSave(env);
    u16 movie = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);
    u16 *doneVar = ScriptReadVar(vm, env);

    *doneVar = FALSE;
    if (PokestarSave_CheckFlag(save, POKESTAR_FLAG_LIST_UNLOCKED, movie) == TRUE &&
        PokestarSave_CheckFlag(save, POKESTAR_FLAG_LIST_ANNOUNCED, movie) == FALSE) {
        PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_ANNOUNCED, movie);
        GFL_OvlLoad(OVERLAY_EVENT_POKESTAR);
        switch (EventPokestar_GetUnlockKind(movie)) {
        case POKESTAR_UNLOCK_NONE:
        case POKESTAR_UNLOCK_PREVIOUS_HIT:
        default:
            *var = POKESTAR_UNLOCK_NOTICE_STANDARD;
            break;
        case POKESTAR_UNLOCK_EVENT_FLAG:
            *var = POKESTAR_UNLOCK_NOTICE_EVENT_FLAG;
            break;
        case POKESTAR_UNLOCK_MIN_GRADE:
            *var = POKESTAR_UNLOCK_NOTICE_MIN_GRADE;
            break;
        case POKESTAR_UNLOCK_HIGH_SCORE:
            *var = POKESTAR_UNLOCK_NOTICE_HIGH_SCORE;
            break;
        case POKESTAR_UNLOCK_ALL_PREVIOUS_HITS:
            *var = POKESTAR_UNLOCK_NOTICE_ALL_PREVIOUS_HITS;
            break;
        case POKESTAR_UNLOCK_FIRST_MOVIE_WATCHED:
            *var = POKESTAR_UNLOCK_NOTICE_FIRST_MOVIE_WATCHED;
            break;
        case POKESTAR_UNLOCK_HIT_AND_EVENT_FLAG:
            *var = POKESTAR_UNLOCK_NOTICE_HIT_AND_EVENT_FLAG;
            break;
        }
        GFL_OvlUnload(OVERLAY_EVENT_POKESTAR);
        *doneVar = TRUE;
    }
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_TestAndSetLevelBit(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);
    PokestarSave *save = Pokestar_GetSave(env);
    u32 level = PokestarSave_GetLevelOfPoints(PokestarSave_GetLevelPoints(save));

    *var = PokestarSave_GetLevelBit(save, level);
    PokestarSave_SetLevelBit(save, level, 1);
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_GetSlotFlag(VM *vm, FieldScriptEnv *env) {
    PokestarSave *save = Pokestar_GetSave(env);
    u16 slot = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);

    *var = PokestarSave_IsSlotWatched(save, slot);
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_SetSlotFlag(VM *vm, FieldScriptEnv *env) {
    PokestarSave *save = Pokestar_GetSave(env);

    PokestarSave_SetSlotWatched(save, ScriptReadAny(vm, env), 1);
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_GetDownloadedMovieStudioCast(VM *vm, FieldScriptEnv *env) {
    PokestarSave *save = Pokestar_GetSave(env);
    u16 slot = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);

    *var = Pokestar_GetDownloadedMovieField(env, slot, POKESTAR_BLOCK_FIELD_STUDIO_CAST, 0);
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_GetMovieActorObjCodes(VM *vm, FieldScriptEnv *env) {
    u8 playerGender = getTrainerGender(GetGameDataPlayerInfo(FieldScriptEnv_GetGameData(env)));
    u16 movie = ScriptReadAny(vm, env);
    u16 *trainerObjCodeVar = ScriptReadVar(vm, env);
    u16 *directorObjCodeVar = ScriptReadVar(vm, env);

    *trainerObjCodeVar = Pokestar_GetTrainerObjCode(
        Pokestar_GetMovieField(movie, playerGender == GENDER_MALE ? POKESTAR_MOVIE_FIELD_MALE_FILM_TRAINER_CLASS
                                                                  : POKESTAR_MOVIE_FIELD_FEMALE_FILM_TRAINER_CLASS));
    *directorObjCodeVar = Pokestar_GetDirectorObjCode(Pokestar_GetMovieField(movie, POKESTAR_MOVIE_FIELD_DIRECTOR));
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_SetSaveSlot(VM *vm, FieldScriptEnv *env) {
    PokestarSave *save = Pokestar_GetSave(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    PokestarSystem *sys = Pokestar_GetSystem(env);

    PokestarSystem_SetSaveSlot(sys, ScriptReadAny(vm, env));
    return TRUE;
}

static BOOL ScriptCommand_Pokestar_GetMovieDirector(VM *vm, FieldScriptEnv *env) {
    u16 movie = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);

    *var = Pokestar_GetMovieField(movie, POKESTAR_MOVIE_FIELD_DIRECTOR);
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_HasAllHitEndings(VM *vm, FieldScriptEnv *env) {
    PokestarSave *save = Pokestar_GetSave(env);
    u16 *var = ScriptReadVar(vm, env);

    if (PokestarSave_CountFlags(save, POKESTAR_FLAG_LIST_HIT_ENDING) == POKESTAR_MOVIE_COUNT) {
        *var = TRUE;
    } else {
        *var = FALSE;
    }
    return FALSE;
}

static BOOL ScriptCommand_Pokestar_OpenRecordMonitor(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    u16 *var = ScriptReadVar(vm, env);
    PokestarSystem **sys = GameData_GetPokestarSystemPtr(gameData);
    PokestarRecordMonitorParam *param = PokestarSetup_CreateRecordMonitorParam(heapId, gsys);
    GameEvent *event =
        GameEvent_CreateOverlayDelegate(gsys, OVERLAY_EVENT_POKESTAR, EventPokestar_CreateScreenEvent, param);

    PokestarSetup_FreeRecordMonitorParam(param);
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

static BOOL ScriptCommand_Pokestar_GetFanGift(VM *vm, FieldScriptEnv *env) {
    static const u16 sGiftColumns[][3] = { { 3, 2, 1 }, { 3, 2, 1 }, { 3, 2, 0 }, { 2, 1, 0 } };
    static const u16 sGiftItems[][4] = {
        { ITEM_PRETTY_WING, ITEM_LAVA_COOKIE, ITEM_LEMONADE, ITEM_FRESH_WATER },
        { ITEM_MAX_REVIVE, ITEM_HYPER_POTION, ITEM_BERRY_JUICE, ITEM_POTION },
        { ITEM_NUGGET, ITEM_MOOMOO_MILK, ITEM_ESCAPE_ROPE, ITEM_FAVORED_MAIL },
        { ITEM_STAR_PIECE, ITEM_OLD_GATEAU, ITEM_RAGE_CANDY_BAR, ITEM_SWEET_HEART },
        { ITEM_FULL_RESTORE, ITEM_BIG_PEARL, ITEM_ENERGY_ROOT, ITEM_ENERGY_POWDER },
    };
    static const u16 sGiftQuantities[][4] = {
        { 1, 5, 5, 1 }, { 1, 5, 1, 1 }, { 1, 5, 1, 1 }, { 1, 5, 1, 1 }, { 1, 1, 1, 1 },
    };
    static const u16 sGiftGroups[] = {
        0,
        POKESTAR_FAN_GIFT_GROUP_NONE,
        POKESTAR_FAN_GIFT_GROUP_NONE,
        1,
        2,
        POKESTAR_FAN_GIFT_GROUP_NONE,
        2,
        2,
        3,
        POKESTAR_FAN_GIFT_GROUP_NONE,
        POKESTAR_FAN_GIFT_GROUP_NONE,
        3,
        POKESTAR_FAN_GIFT_GROUP_NONE,
        3,
        POKESTAR_FAN_GIFT_GROUP_NONE,
        POKESTAR_FAN_GIFT_GROUP_NONE,
        3,
        POKESTAR_FAN_GIFT_GROUP_NONE,
        POKESTAR_FAN_GIFT_GROUP_NONE,
        POKESTAR_FAN_GIFT_GROUP_NONE,
        4,
        4,
    };
    u16 slot = ScriptReadAny(vm, env);
    u16 fanIndex = ScriptReadAny(vm, env);
    u16 *itemVar = ScriptReadVar(vm, env);
    u16 *quantityVar = ScriptReadVar(vm, env);
    u16 ending = Pokestar_GetDownloadedMovieField(env, slot, POKESTAR_BLOCK_FIELD_ENDING, 0);
    u16 multiplierIndex =
        Pokestar_GetMovieField((u16)Pokestar_GetDownloadedMovieField(env, slot, POKESTAR_BLOCK_FIELD_MOVIE, 0),
                               POKESTAR_MOVIE_FIELD_SCORE_MULTIPLIER) /
            2 -
        1;
    u16 column = sGiftColumns[multiplierIndex][ending];
    u16 row = sGiftGroups[fanIndex];

    if (row != POKESTAR_FAN_GIFT_GROUP_NONE) {
        *itemVar = sGiftItems[row][column];
        *quantityVar = sGiftQuantities[row][column];
    } else {
        *itemVar = ITEM_NONE;
        *quantityVar = 0;
    }
    return FALSE;
}

const FieldScriptCommand POKESTAR_SCRIPT_COMMANDS[] = {
    ScriptCommand_Pokestar_Film,
    ScriptCommand_Pokestar_WatchSlot,
    ScriptCommand_Pokestar_PickMovie,
    ScriptCommand_Pokestar_OpenMenu,
    ScriptCommand_Pokestar_SetSaveSlot,
    ScriptCommand_Pokestar_SetMessageWord,
    ScriptCommand_Pokestar_GetMovieFlag,
    ScriptCommand_Pokestar_SetMovieFlag,
    ScriptCommand_Pokestar_CountDownloadedMovies,
    ScriptCommand_Pokestar_CheckDownloadedMovie,
    ScriptCommand_Pokestar_GetDownloadedMovieResult,
    ScriptCommand_Pokestar_Create,
    ScriptCommand_Pokestar_Free,
    ScriptCommand_Pokestar_SelectCast,
    ScriptCommand_Pokestar_SetUsePlayerCast,
    ScriptCommand_Pokestar_GetNewUnlockKind,
    ScriptCommand_Pokestar_TestAndSetLevelBit,
    ScriptCommand_Pokestar_GetSlotFlag,
    ScriptCommand_Pokestar_GetDownloadedMovieStudioCast,
    ScriptCommand_Pokestar_GetMovieActorObjCodes,
    ScriptCommand_Pokestar_GetMovieDirector,
    ScriptCommand_Pokestar_HasAllHitEndings,
    ScriptCommand_Pokestar_SetSlotFlag,
    ScriptCommand_Pokestar_OpenRecordMonitor,
    ScriptCommand_Pokestar_GetFanGift,
    ScriptCommand_Pokestar_CountMovieFlags,
    ScriptCommand_Pokestar_WatchBlock,
    (FieldScriptCommand)0xFFFFFFFF,
};
