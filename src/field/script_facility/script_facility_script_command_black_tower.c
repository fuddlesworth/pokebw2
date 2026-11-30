#include "types.h"
#include "battle/facility/facility_tool.h"
#include "constants/version.h"
#include "field/actor/actor.h"
#include "field/gimmick/gimmick_infinity_dungeon.h"
#include "field/gimmick/gimmick_infinity_dungeon_gimmick.h"
#include "field/gimmick/gimmick_infinity_dungeon_rooms.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "gfl/gfl_random.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_word_set.h"

// The script plugin of the Black Tower and White Treehollow (plugin 9), commands from 1000. The actors that the
// commands take are numbered from 0xb0

typedef struct {
    u32 unk0;
    u32 unk4;
} BlackTowerUnkPair;

static const BlackTowerUnkPair *BlackTower_GetAreaPair(FieldScriptEnv *env);

static BOOL ScriptCommand_BlackTower_CreateWalls(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);

    InfinityDungeon_CreateCurrentWalls(gsys, InfinityDungeonGimmick_GetDungeon(GSYS_GetField(gsys)));
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_ChangeRoom(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 a = ScriptReadAny(vm, env);
    u16 b = ScriptReadAny(vm, env);
    u16 c = ScriptReadAny(vm, env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);

    InfinityDungeonGimmick_CallRoomChange(work, gsys, InfinityDungeonGimmick_GetDungeon(GSYS_GetField(gsys)), a, c, b);
    return TRUE;
}

static BOOL ScriptCommand_BlackTower_ChangeFloor(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 a = ScriptReadAny(vm, env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);

    InfinityDungeonGimmick_CallFloorChange(work, gsys, InfinityDungeonGimmick_GetDungeon(GSYS_GetField(gsys)), a);
    return TRUE;
}

static BOOL ScriptCommand_BlackTower_SetProgress(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env));
    SaveControl *save = GameData_GetSaveControl(gameData);
    u8 value = ScriptReadAny(vm, env);
    u16 version = GameData_GetMyCity(gameData);

    KeyDataSave_SetProgress(getKeyDataBlkAddress(save), value, version);
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_StartRun(VM *vm, FieldScriptEnv *env) {
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    u32 random = GFL_RandomMT();
    KeyDataSave *keyData = getKeyDataBlkAddress(save);
    TrainerGameInfoSave *gameInfo = getTrainerGameInfoAddress(save);

    KeyDataSave_ClearRun(keyData);
    KeyDataSave_SetMoney(keyData, getCash(gameInfo));
    KeyDataSave_SetSeed(keyData, random);
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_GetFloorInArea(VM *vm, FieldScriptEnv *env) {
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    u16 *var = ScriptReadVar(vm, env);

    *var = KeyDataSave_GetFloorInArea(getKeyDataBlkAddress(save));
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_GetArea(VM *vm, FieldScriptEnv *env) {
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    u16 *var = ScriptReadVar(vm, env);

    *var = KeyDataSave_GetArea(getKeyDataBlkAddress(save));
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_CallBattleEvent(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    u8 actor = GetActorUID(ScriptWork_GetParentActor(work)) - 0xb0;

    ScriptWork_CallEvent(work, InfinityDungeon_CreateBattleEvent(gsys, field, actor));
    return TRUE;
}

static BOOL ScriptCommand_BlackTower_CallDoorEvent(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    u16 a = ScriptReadAny(vm, env);
    u16 b = ScriptReadAny(vm, env);

    ScriptWork_CallEvent(work, InfinityDungeonGimmick_CreateDoorEvent(gsys, field, b, a));
    return TRUE;
}

static BOOL ScriptCommand_BlackTower_CallMachineEvent(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    ScriptWork_CallEvent(work, InfinityDungeonGimmick_CreateMachineEvent(gsys, GSYS_GetField(gsys)));
    return TRUE;
}

static BOOL ScriptCommand_BlackTower_CallLiftEvent(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    ScriptWork_CallEvent(work, InfinityDungeonGimmick_CreateLiftEvent(gsys, GSYS_GetField(gsys)));
    return TRUE;
}

static BOOL ScriptCommand_BlackTower_GetAreaTrainerCode(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = BlackTower_GetAreaPair(env)->unk0;
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_SetTrainerDefeated(VM *vm, FieldScriptEnv *env) {
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    u16 actor = ScriptReadAny(vm, env) - 0xb0;
    u16 set = ScriptReadAny(vm, env);
    KeyDataSave *keyData = getKeyDataBlkAddress(save);

    KeyDataSave_SetTrainerDefeated(keyData, KeyDataSave_GetFloorInArea(keyData), actor, set);
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_IsTrainerDefeated(VM *vm, FieldScriptEnv *env) {
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    u16 actor = ScriptReadAny(vm, env) - 0xb0;
    u16 *var = ScriptReadVar(vm, env);
    KeyDataSave *keyData = getKeyDataBlkAddress(save);

    *var = KeyDataSave_IsTrainerDefeated(keyData, KeyDataSave_GetFloorInArea(keyData), actor);
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_GetNpcScript(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    u16 *var = ScriptReadVar(vm, env);
    FieldActor *actor = ScriptWork_GetParentActor(FieldScriptEnv_GetScriptWork(env));
    SaveControl *save = GameData_GetSaveControl(gameData);
    u16 objCode = FieldActor_GetObjCode(actor);
    InfinityDungeon *dungeon = InfinityDungeonGimmick_GetDungeon(GSYS_GetField(gsys));
    u8 index = GetActorUID(actor) - 0xb0;

    *var = InfinityDungeon_GetNpcScript(getKeyDataBlkAddress(save), dungeon, objCode, index);
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_GetAreaValue(VM *vm, FieldScriptEnv *env) {
    u16 *var = ScriptReadVar(vm, env);

    *var = BlackTower_GetAreaPair(env)->unk4;
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_GetNpcKind(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 objCode = FieldActor_GetObjCode(ScriptWork_GetParentActor(work));
    u16 *var = ScriptReadVar(vm, env);

    if (objCode == 0x32) {
        *var = 2;
    } else if (objCode == 0x33) {
        *var = 1;
    } else {
        *var = 0;
    }
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_SetSpecialTrainerFlag(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(gsys));
    Field *field = GSYS_GetField(gsys);
    u16 a = ScriptReadAny(vm, env);
    u16 set = ScriptReadAny(vm, env);
    KeyDataSave *keyData = getKeyDataBlkAddress(save);

    KeyDataSave_SetFlag(keyData, InfinityDungeon_FindSpecialTrainer(InfinityDungeonGimmick_GetDungeon(field), a), set);
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_GetSpecialTrainerFlag(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    Field *field = GSYS_GetField(gsys);
    SaveControl *save = GameData_GetSaveControl(gameData);
    u16 a = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);
    KeyDataSave *keyData = getKeyDataBlkAddress(save);

    *var =
        KeyDataSave_IsFlagSet(keyData, InfinityDungeon_FindSpecialTrainer(InfinityDungeonGimmick_GetDungeon(field), a));
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_GetGoalFloor(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(gsys));
    InfinityDungeon *dungeon = InfinityDungeonGimmick_GetDungeon(GSYS_GetField(gsys));
    u16 *var = ScriptReadVar(vm, env);
    u8 level = KeyDataSave_GetArea(getKeyDataBlkAddress(save));
    u32 unk = InfinityDungeon_GetGoalFloor(dungeon);

    *var = unk + KeyDataSave_GetAreaFirstFloor(level) + 1;
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_GetRoomNpcCount(VM *vm, FieldScriptEnv *env) {
    InfinityDungeon *dungeon = InfinityDungeonGimmick_GetDungeon(GSYS_GetField(FieldScriptEnv_GetGameSystem(env)));
    u16 *var = ScriptReadVar(vm, env);

    *var = InfinityDungeon_GetRoomNpcCount(dungeon->floors[dungeon->targetFloor].rooms[dungeon->targetRoom].type);
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_GetTrainerClass(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(gsys));
    HeapID heapId = Field_GetHeapID(GSYS_GetField(gsys));
    u16 a = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);

    *var = BattleInst_GetRomTrainerClass(0x106, a, heapId);
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_IsInChallenge(VM *vm, FieldScriptEnv *env) {
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    u16 *var = ScriptReadVar(vm, env);

    *var = KeyDataSave_IsInChallenge(getKeyDataBlkAddress(save));
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_SetInChallenge(VM *vm, FieldScriptEnv *env) {
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    u8 value = ScriptReadAny(vm, env);

    KeyDataSave_SetInChallenge(getKeyDataBlkAddress(save), value);
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_GetTrainerId(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(gsys));
    InfinityDungeon *dungeon = InfinityDungeonGimmick_GetDungeon(GSYS_GetField(gsys));
    u8 actor = ScriptReadAny(vm, env) - 0xb0;
    u16 *var = ScriptReadVar(vm, env);

    *var = InfinityDungeon_GetTrainerId(dungeon, KeyDataSave_GetFloorInArea(getKeyDataBlkAddress(save)), actor);
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_GetVersion(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    InfinityDungeon *dungeon = InfinityDungeonGimmick_GetDungeon(GSYS_GetField(gsys));
    u16 *var = ScriptReadVar(vm, env);

    *var = InfinityDungeon_GetVersion(dungeon);
    return FALSE;
}

// What ScriptCommand_BlackTower_GetInfo is asked for
// 7 and 8 are unused
enum {
    BLACK_TOWER_INFO_AREA_FIRST_FLOOR,
    BLACK_TOWER_INFO_AREA_FLOOR_COUNT,
    BLACK_TOWER_INFO_ROOM,
    BLACK_TOWER_INFO_TRAINER_COUNT,
    BLACK_TOWER_INFO_DEFEATED_TRAINERS,
    BLACK_TOWER_INFO_IS_BELOW_GOAL,
    BLACK_TOWER_INFO_FLOOR_IN_AREA,
    BLACK_TOWER_INFO_REWARD_ITEM = 9,
    BLACK_TOWER_INFO_REWARD_COUNT,
    BLACK_TOWER_INFO_NO_PROGRESS,
};

static BOOL ScriptCommand_BlackTower_GetInfo(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    InfinityDungeon *dungeon = InfinityDungeonGimmick_GetDungeon(GSYS_GetField(gsys));
    u16 info = ScriptReadAny(vm, env);
    u16 arg = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);
    KeyDataSave *keyData =
        getKeyDataBlkAddress(GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env))));
    u8 value;
    u8 progress1;

    switch (info) {
    case BLACK_TOWER_INFO_AREA_FIRST_FLOOR:
        *var = KeyDataSave_GetAreaFirstFloor((u8)arg);
        break;
    case BLACK_TOWER_INFO_AREA_FLOOR_COUNT:
        *var = KeyDataSave_GetAreaFloorCount(arg);
        break;
    case BLACK_TOWER_INFO_ROOM:
        *var = KeyDataSave_GetRoom(keyData);
        break;
    case BLACK_TOWER_INFO_FLOOR_IN_AREA:
        *var = KeyDataSave_GetFloorInArea(keyData);
        break;
    case BLACK_TOWER_INFO_TRAINER_COUNT:
        *var = InfinityDungeon_CountTrainers(dungeon);
        break;
    case BLACK_TOWER_INFO_DEFEATED_TRAINERS:
        *var = KeyDataSave_CountDefeatedTrainers(keyData);
        break;
    case BLACK_TOWER_INFO_IS_BELOW_GOAL:
        value = KeyDataSave_GetRoom(keyData);
        *var = InfinityDungeon_IsBelowGoal(dungeon, KeyDataSave_GetFloorInArea(keyData), value);
        break;
    case BLACK_TOWER_INFO_REWARD_ITEM:
        *var = dungeon->rewardItem;
        break;
    case BLACK_TOWER_INFO_REWARD_COUNT:
        *var = dungeon->rewardCount;
        break;
    case BLACK_TOWER_INFO_NO_PROGRESS:
        value = KeyDataSave_GetProgress(keyData, 0);
        progress1 = KeyDataSave_GetProgress(keyData, 1);
        if (value == 0 && progress1 == 0) {
            *var = TRUE;
        } else {
            *var = FALSE;
        }
        break;
    }
    return FALSE;
}

// Used when InfinityDungeon_GetVersion returns VERSION_BLACK2
static const BlackTowerUnkPair sUnkPairsBlack2[] = {
    { 0xb8, 0x22 }, { 0xba, 0x23 }, { 0xbc, 0x24 }, { 0xbe, 0x25 },  { 0xc0, 0x20 },  { 0xc2, 0x1f },
    { 0xc4, 0x1e }, { 0xc6, 0x21 }, { 0xc8, 0x20 }, { 0xca, 0x130 }, { 0x1f9, 0x21 },
};

static const BlackTowerUnkPair sUnkPairs[] = {
    { 0xb7, 0x23 }, { 0xb9, 0x22 }, { 0xbb, 0x25 }, { 0xbd, 0x24 },  { 0xbf, 0x21 },  { 0xc1, 0x1e },
    { 0xc3, 0x1f }, { 0xc5, 0x20 }, { 0xc7, 0x21 }, { 0xc9, 0x130 }, { 0x1f8, 0x20 },
};

static const BlackTowerUnkPair *BlackTower_GetAreaPair(FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    InfinityDungeon *dungeon = InfinityDungeonGimmick_GetDungeon(GSYS_GetField(gsys));
    u8 level = KeyDataSave_GetArea(getKeyDataBlkAddress(GameData_GetSaveControl(GSYS_GetGameData(gsys))));
    u32 version = InfinityDungeon_GetVersion(dungeon);
    const BlackTowerUnkPair *pairs = version == VERSION_BLACK2 ? sUnkPairsBlack2 : sUnkPairs;

    if (level == 9 && version != GAME_VERSION) {
        level++;
    }
    return &pairs[level];
}

static BOOL ScriptCommand_BlackTower_IsTargetSlot(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    InfinityDungeon *dungeon = InfinityDungeonGimmick_GetDungeon(GSYS_GetField(gsys));
    KeyDataSave *keyData = getKeyDataBlkAddress(GameData_GetSaveControl(GSYS_GetGameData(gsys)));
    u16 actor = ScriptReadAny(vm, env) - 0xb0;
    u16 *var = ScriptReadVar(vm, env);

    *var = InfinityDungeon_IsTargetSlot(dungeon, KeyDataSave_GetFloorInArea(keyData), actor);
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_GetNpcScriptByResult(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    u16 a = ScriptReadAny(vm, env);
    u16 *var = ScriptReadVar(vm, env);
    FieldActor *actor = ScriptWork_GetParentActor(FieldScriptEnv_GetScriptWork(env));
    SaveControl *save = GameData_GetSaveControl(gameData);
    u16 objCode = FieldActor_GetObjCode(actor);
    InfinityDungeon *dungeon = InfinityDungeonGimmick_GetDungeon(GSYS_GetField(gsys));

    *var = InfinityDungeon_GetNpcScriptByResult(getKeyDataBlkAddress(save), dungeon, objCode, a);
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_HasEarnedMoney(VM *vm, FieldScriptEnv *env) {
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    KeyDataSave *keyData = getKeyDataBlkAddress(save);
    TrainerGameInfoSave *gameInfo = getTrainerGameInfoAddress(save);
    u16 *var = ScriptReadVar(vm, env);
    u32 cash = getCash(gameInfo);

    if (cash > KeyDataSave_GetMoney(keyData)) {
        *var = TRUE;
    } else {
        *var = FALSE;
    }
    return FALSE;
}

static BOOL ScriptCommand_BlackTower_TakeEarnedMoney(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    SaveControl *save = GameData_GetSaveControl(GSYS_GetGameData(gsys));
    KeyDataSave *keyData = getKeyDataBlkAddress(save);
    TrainerGameInfoSave *gameInfo = getTrainerGameInfoAddress(save);
    u16 wordIndex = ScriptReadAny(vm, env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    u32 cash = getCash(gameInfo);
    u32 start = KeyDataSave_GetMoney(keyData);
    u32 amount;

    if (cash > start) {
        amount = cash - start;
        if (amount > 9999999) {
            amount = 9999999;
        }
        if (amount > cash) {
            amount = cash;
        }
        WordSetNumber(wordSet, wordIndex, amount, 7, 0, 1);
        subCashFromTotal(gameInfo, amount);
    }
    return FALSE;
}

const FieldScriptCommand BLACK_TOWER_SCRIPT_COMMANDS[] = {
    ScriptCommand_BlackTower_CreateWalls,
    ScriptCommand_BlackTower_ChangeRoom,
    NULL,
    ScriptCommand_BlackTower_StartRun,
    ScriptCommand_BlackTower_GetFloorInArea,
    ScriptCommand_BlackTower_ChangeFloor,
    ScriptCommand_BlackTower_GetArea,
    ScriptCommand_BlackTower_CallBattleEvent,
    ScriptCommand_BlackTower_GetAreaTrainerCode,
    ScriptCommand_BlackTower_SetTrainerDefeated,
    ScriptCommand_BlackTower_GetAreaValue,
    ScriptCommand_BlackTower_IsTrainerDefeated,
    ScriptCommand_BlackTower_GetNpcScript,
    ScriptCommand_BlackTower_GetNpcKind,
    ScriptCommand_BlackTower_GetSpecialTrainerFlag,
    ScriptCommand_BlackTower_SetSpecialTrainerFlag,
    ScriptCommand_BlackTower_CallDoorEvent,
    ScriptCommand_BlackTower_GetGoalFloor,
    ScriptCommand_BlackTower_GetTrainerClass,
    ScriptCommand_BlackTower_SetProgress,
    ScriptCommand_BlackTower_IsInChallenge,
    ScriptCommand_BlackTower_SetInChallenge,
    ScriptCommand_BlackTower_GetTrainerId,
    ScriptCommand_BlackTower_GetVersion,
    ScriptCommand_BlackTower_GetInfo,
    ScriptCommand_BlackTower_CallMachineEvent,
    ScriptCommand_BlackTower_IsTargetSlot,
    ScriptCommand_BlackTower_GetNpcScriptByResult,
    ScriptCommand_BlackTower_GetRoomNpcCount,
    ScriptCommand_BlackTower_HasEarnedMoney,
    ScriptCommand_BlackTower_CallLiftEvent,
    ScriptCommand_BlackTower_TakeEarnedMoney,
    (FieldScriptCommand)0xFFFFFFFF,
};
