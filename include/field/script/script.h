#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_H

#include "types.h"
#include "field/map/map.h"
#include "field/script/script_command_stadium.h"
#include "field/script/script_trainer_script.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/game/game_event.h"
#include "system/ui/ui_time_icon.h"

// What ScriptWork_GetFieldWork returns: the field's message BG system and the field, or NULLs outside the field
typedef struct {
    FieldMessageBG *messageBGSystem;
    Field *field;
} ScriptFieldWork;

// What a ScriptWork holds in magic while it is alive
#define SCRIPT_WORK_MAGIC 0x3643f

// Fields accessed by the field script work helpers; the remaining storage is not yet identified.
struct ScriptWork {
    u32 magic;
    u16 scriptId;
    u16 pad06;
    FieldActor *parentActor;
    HeapID heapId;
    u16 pad0E;
    GameSystem *gsys;
    GameEvent *event;
    ScriptFieldWork fieldWork;
    // The parameter the script was created with
    u32 param;
    u32 reducedFeatureLevel;
    u32 featureLevel;
    WordSet *wordSet;
    StringBuf *mainStringBuf;
    StringBuf *altStringBuf;
    // The font of a sign written in another font, which closing the sign frees
    Font *signFont;
    void *userHeap;
    // A bit per sound effect player that the script waits on
    u8 seBitMask;
    u8 pad41[3];
    TrainerClashSlot trainerState[2];
    u16 localWork[0x62];
    FieldActorAnimProc *actorAnimProc;
    StadiumTrainerEntry *stadiumTrainers;
    ScriptSubwork *subwork;
};

// The list menu of a script, which the script fills with options and then shows
typedef struct {
    u16 x;
    u16 y;
    u16 cursor;
    // Bit 7 makes the rows taller
    u8 flags;
    // 1 to put the menu's right edge at x
    u8 align;
    u16 *result;
    WordSet *wordSet;
    BOOL ownsMessageData;
    MessageData *messageData;
    ListMenuOption *options;
    ListMenuUI *ui;
    // What the description window shows for each option
    StringBuf *descriptions[32];
} ScriptListMenu;

// What actorWork holds: the actor that a message balloon is over, and where the balloon goes
typedef struct {
    u16 actorId;
    // An ACTOR_MSG_WIN_ type
    u16 windowType;
    // The actor's position plus offset
    VecFx32 pos;
    VecFx32 actorPosition;
    VecFx32 offset;
} ScriptActorWork;

struct ScriptSubwork {
    ScriptWork *work;
    GameSystem *gsys;
    GameData *gameData;
    MMSystem *mmSystem;
    TCB *playerGridEventTCB;
    FieldActionCommandTCB *actionCommandTasks[8];
    ScriptListMenu listMenu;
    ScriptActorWork actorWork;
    // The message window open, which the registered sub-event says the kind of: a FieldMessageWindow (the system
    // message window), InfoMessageWindow, SignMessageWindow, CheckerMessageWindow or ActorMessageWindow
    void *mapDisplayInfo;
    WaitIcon *specialMessageIcon;
    u8 actorMessagePositionActual;
    u8 actorMessagePosition;
    u16 waitCounter;
    u32 nowPkmVoice;
    ElevatorFloor *elevatorTable;
};

struct FieldScriptEnvArgs {
    u16 zoneId;
    u16 scriptId;
    u32 featureLevel;
    u32 reducedFeatureLevel;
    ScriptWork *work;
};

struct FieldScriptEnv {
    HeapID heapId;
    u16 pad02;
    FieldScriptEnvArgs args;
    MessageData *messageData;
    u16 messageFileNumber;
    u8 vmIndex;
    u8 pad1B;
    void *ownedHeap;
    ScriptSubwork *subwork;
};

// The work a field subprocess's callback gets, which the callback frees
typedef struct {
    void *resource;
    u16 *data;
} ScriptProcCallbackWork;

struct ScriptOverlayWork {
    void *resource;
    BagScriptResult *data;
    void (*cleanup)(ScriptOverlayWork *work);
};

extern const char data_ov012_0216e1e4[];
extern const char data_ov012_0216e208[];
extern const char data_ov012_0216e1b4[];

ScriptSubwork *InitScriptSubwork(ScriptWork *work, HeapID heapId);
void FreeScriptSubwork(ScriptSubwork *subwork);
FieldScriptEnv *CreateFieldScriptEnv(const FieldScriptEnvArgs *args, HeapID heapId);
void FreeFieldScriptEnv(FieldScriptEnv *env);
u32 FieldScriptEnv_IsReducedFeatureLevel(FieldScriptEnv *env);
u32 FieldScriptEnv_GetFeatureLevel(FieldScriptEnv *env);
void FieldScriptEnv_RemoveActionCommandTasks(FieldScriptEnv *env);
// InitListMenu's align: x is the list's left edge, or its right edge
enum {
    LIST_MENU_ANCHOR_TOP_LEFT,
    LIST_MENU_ANCHOR_TOP_RIGHT,
};

// A list menu item without a description: the scripts pass 0xffff as ListMenuAdd's description
#define LIST_MENU_DESCRIPTION_NONE 0xffff
void InitListMenu(FieldScriptEnv *env, u16 x, u16 y, u16 cursor, u16 flags, u32 align, u16 *result, WordSet *wordSet,
                  MessageData *messageData);
void AddItemToListMenu(FieldScriptEnv *env, u32 messageId, u32 descriptionId, u32 value, StringBuf *expanded,
                       StringBuf *temp);
void FieldScriptEnv_ShowListMenu(FieldScriptEnv *env);
void FreeListMenuWork(ScriptListMenu *menu);
BOOL FieldScriptEnv_UpdateListMenu(FieldScriptEnv *env);
BOOL FieldScriptEnv_UpdateListMenuEx(FieldScriptEnv *env);
void ListMenu_ShowDescription(BmpMenuList *list, s32 value, u8 init);
FieldMessageBG *FieldScriptEnv_GetMessageBGSystem(FieldScriptEnv *env);
MessageData *GetFieldScriptMessageData(FieldScriptEnv *env);
u16 GetFieldScriptMessageFileNumber(FieldScriptEnv *env);
// The script's open message window, a FieldMessageWindow, InfoMessageWindow, SignMessageWindow, CheckerMessageWindow or
// ActorMessageWindow
void setMapDisplayInfoPtr(FieldScriptEnv *env, void *info);
void *getMapDisplayInfoPtr(FieldScriptEnv *env);
void SetSpecialMessageIconPtr(FieldScriptEnv *env, WaitIcon *icon);
WaitIcon *GetSpecialMessageIconPtr(FieldScriptEnv *env);
ScriptActorWork *GetFieldScriptActorWork(FieldScriptEnv *env);
u8 ActorMessageWindow_GetPositionActual(FieldScriptEnv *env);
void ActorMessageWindow_SetPositionActual(FieldScriptEnv *env, u8 pos);
u8 ActorMessageWindow_GetPosition(FieldScriptEnv *env);
void ActorMessageWindow_SetPosition(FieldScriptEnv *env, u8 pos);

// Runs a script from an event, and returns its work
ScriptWork *EventScriptCall_Start(GameEvent *event, u16 scriptId, FieldActor *actor, u32 param, HeapID heapId);
ScriptWork *ScriptWork_Create(HeapID heapId, GameSystem *gsys, GameEvent *event, u16 scriptId, u32 param,
                              u32 featureLevel);
void ScriptWork_Free(ScriptWork *work);
// Sets the script's parameters, which it reads from its work vars 0x8000 to 0x8003
void ScriptWork_SetParams(ScriptWork *work, u16 value8000, u32 value8001, u16 value8002, u16 value8003);
void FieldScript_ResetMapLocalEvents(EventWork *eventWork);
const u8 *FieldScript_GetInitSCRID(const u8 *script, u32 mode, u16 *scriptId);
u16 FieldScript_GetSceneChangeSCRID(GameData *gameData, const u8 *script, u32 mode);
GameEvent *FieldScript_CheckSceneChangeEvent(GameSystem *gsys, HeapID heapId);
u32 FieldScript_CallZoneInitCore(GameSystem *gsys, u32 unused, u32 mode, u32 featureLevel);
void FieldScript_CallOnZoneReload(GameSystem *gsys, u32 unused);
void FieldScript_CallOnZoneNewLoad(GameSystem *gsys, u32 unused);
void FieldScript_CallOnZoneInit(GameSystem *gsys, u32 unused);
void FieldScript_CallPlayerInitSetup(GameSystem *gsys, u32 unused);
void FieldScript_CallPlayerPostHOFSetup(GameSystem *gsys, u32 unused);
void resetRebattleTrainers(EventWork *eventWork);

// A field script command. env is the running script's environment
typedef BOOL (*FieldScriptCommand)(VM *vm, FieldScriptEnv *env);

extern const FieldScriptCommand EVCMD_TABLE[];
extern const u32 EVCMD_MAX;

u32 FieldScript_IsVMFeatureSetReduced(u32 featureLevel);
BOOL FieldScript_CheckSCRID(u16 scriptId);
u32 FieldScript_ResolveSCRID(u32 zoneId, u16 scriptId, u16 *fileId, u16 *messageArcId, u16 *messageFileNumber);
void *FieldScript_LoadData(u16 fileId, HeapID heapId);
void FieldScript_ThrowOpcodeAccessError(void);
BOOL FieldScript_OpcodeGuard(VM *vm, void *env, void *gsys, u16 cmd);
void FieldScript_AttachOpcodeGuard(VM *vm);

BOOL ScriptCommand_Vm_VMNop(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMNop2(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMHalt(VM *vm, FieldScriptEnv *env);
BOOL swapToScriptCommandEnvirDecPauseCtr(VM *vm, void *env);
BOOL ScriptCommand_Vm_VMSleep(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMCall(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMReturn(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_DebugPrint(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_DebugStack(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMRegSet8(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMRegSet32(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMRegMov(VM *vm, FieldScriptEnv *env);
u8 VMCmp(u32 left, u32 right);
BOOL ScriptCommand_Vm_VMRegCmp8(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMRegCmpConst8(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_WorkCmpConst(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_WorkCmpWork(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_RTCallGlobalAsync(VM *vm, FieldScriptEnv *env);
BOOL ScriptNative_WaitFinishSubScript(VM *vm, void *data);
BOOL ScriptCommand_Vm_RTCallGlobal(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMStackPushConst(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMStackPush(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMStackPop(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMStackDiscard(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMStackAdd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMStackSub(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMStackMul(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMStackDiv(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMStackPushFlag(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Network_GameCommTryBoot(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Network_GameCommPause(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Network_GameCommResume(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Network_FieldSubscreenIsEnabled(VM *vm, FieldScriptEnv *env);
// scrcmd_phrase_select.c and scrcmd_weather.c
BOOL ScriptCommand_PhraseSelect_CallPhraseSelect(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Weather_FieldSetWeather(VM *vm, FieldScriptEnv *env);
// scrcmd_ndemo.c: the scenes with N, which overlay 155 plays
BOOL ScriptCommand_NDemo_NDemoStart(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_NDemo_NDemoEnd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_NDemo_NDemoReadyTalkMotion(VM *vm, FieldScriptEnv *env);
// enceff.c: the count of the trainer IDs of the Pokémon the player didn't catch
BOOL ScriptCommand_EncounterEffect_StartCountOtherOtIdsTask(VM *vm, FieldScriptEnv *env);
// fldeff_cut.c: the League's lift, the beacon commands, the Pass Power that ran out and its flash
BOOL ScriptCommand_FieldEffectCut_CallLeagueLiftWarp(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldEffectCut_BroadcastGameBeacon(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldEffectCut_PassPowerPopDepletedID(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldEffectCut_CallPassPowerFlash(VM *vm, FieldScriptEnv *env);
// fldeff_leaves.c: the player sinking into a pile of leaves
BOOL ScriptCommand_FieldEffectLeaves_CallLeafPileStuck(VM *vm, FieldScriptEnv *env);

BOOL ScriptCommand_Leaves_PokemonDexCheckHabitatList(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Leaves_KeyInfoGetMyCityProgress(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Leaves_WorldTournamentIsTrainerBeaten(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Leaves_GetWifiHistoryCountryCount(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Leaves_UnityTowerGetVisitorCount(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Leaves_MarkPartnerCandidate(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Leaves_UnityTowerGetVisitorParam(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Leaves_UnityTowerSetRatingLevel(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Leaves_UnityTowerSetHobby(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Leaves_UnityTowerGetHobby(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Leaves_UnityTowerSetFloor(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Leaves_UnityTowerInitVisitorMessage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Leaves_UnityTowerGetVisitorCountry(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Network_FieldSubscreenDisable(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareCheckSpawnFlag(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareBreed(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareResetSeed(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareCallPokemonSelect(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareDeposit(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareWithdraw(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareGetPkmCount(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareCalculationEggSpawnChance(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareGetSpecies(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareGetForme(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareGetSex(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareCalculationNewLevel(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareCalculationLevelGain(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareCalculationWithdrawCost(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DayCare_DayCareGetSexForNamePrint(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMStackCmp(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_RTReserveScript(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_FieldGetContinueFlag(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_FlagSet(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_FlagReset(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_FlagGet(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_WorkAdd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_WorkSub(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_WorkMul(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_WorkDiv(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_WorkMod(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_WorkAnd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_WorkOr(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_WorkSetConst(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_WorkGet(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_WorkSet(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_RTEndGlobal(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMJump(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMJumpIf(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_VMCallIf(VM *vm, FieldScriptEnv *env);
BOOL testAB(VM *vm, void *env);
BOOL ScriptCommand_Vm_ABKeyWait(VM *vm, FieldScriptEnv *env);
BOOL ScriptNative_LastKeyWait(VM *vm, void *env);
BOOL ScriptCommand_Vm_LastKeyWait(VM *vm, FieldScriptEnv *env);
BOOL PauseEventMModels(VM *vm, FieldScriptEnv *env);
void EnableAllActorsMovementScript(FieldScriptEnv *env);
// The work of the event that finishes the script's sub events, one by one
typedef struct {
    GameSystem *gsys;
    FieldScriptEnv *env;
    ScriptWork *scriptWork;
    u32 state;
    s32 index;
    s32 count;
} FinishScriptSubEventsWork;

// The script's sub events, which run beside it until it ends: FieldScriptSubEvent_Register's IDs, by which
// FIELD_SCRIPT_SUB_EVENT_FINISH_FUNCS finishes them. 14 has no finish function
// 14 has no finish function
enum {
    SCRIPT_SUB_EVENT_EV_CAMERA,
    // The message windows: the system's, an actor's balloon, the message that the mouth moves with, a sign, the
    // numbered windows and the checkered window
    SCRIPT_SUB_EVENT_SYSTEM_MESSAGE,
    SCRIPT_SUB_EVENT_ACTOR_MESSAGE,
    SCRIPT_SUB_EVENT_MESSAGE,
    SCRIPT_SUB_EVENT_SIGN,
    SCRIPT_SUB_EVENT_MULTI_MESSAGE,
    SCRIPT_SUB_EVENT_CHECKER_MESSAGE,
    SCRIPT_SUB_EVENT_N_DEMO,
    SCRIPT_SUB_EVENT_SUBSCREEN,
    SCRIPT_SUB_EVENT_AUTOSCROLL,
    SCRIPT_SUB_EVENT_BGM_PUSH,
    SCRIPT_SUB_EVENT_GAME_COMM_PAUSE,
    SCRIPT_SUB_EVENT_BGM_VOLUME,
    SCRIPT_SUB_EVENT_BGM_PLAY,
    SCRIPT_SUB_EVENT_MAX = 15,
};

// Returns TRUE once the sub event is finished
typedef BOOL (*FieldScriptSubEventFinishFunction)(FinishScriptSubEventsWork *work, u32 *state);

extern const FieldScriptSubEventFinishFunction FIELD_SCRIPT_SUB_EVENT_FINISH_FUNCS[SCRIPT_SUB_EVENT_MAX];
// scrcmd_network.c: tries to boot the game's communication again
BOOL GameCommPause_Finish(FinishScriptSubEventsWork *work, u32 *state);
// scrcmd_ndemo.c
BOOL FieldScriptSubEventFinish_NDemo(FinishScriptSubEventsWork *work, u32 *state);

GameEventReturnCode EventFinishScriptSubEvents_Callback(GameEvent *event, u32 *state, void *data);
GameEvent *EventFinishScriptSubEvents_Create(FieldScriptEnv *env);
BOOL ScriptCommand_Vm_ActorsPauseAll(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_ActorsUnpauseAll(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Vm_FinishAllEvents(VM *vm, FieldScriptEnv *env);

GameSystem *FieldScriptEnv_GetGameSystem(FieldScriptEnv *env);
GameData *FieldScriptEnv_GetGameData(FieldScriptEnv *env);
u16 FieldScriptEnv_GetZoneID(FieldScriptEnv *env);
HeapID FieldScriptEnv_GetHeapID(FieldScriptEnv *env);
u16 GetScriptEnvZoneID(FieldScriptEnv *env);
ScriptWork *FieldScriptEnv_GetScriptWork(FieldScriptEnv *env);
void FieldScriptEnv_SetPlayerGridEventTCB(FieldScriptEnv *env, TCB *task);
TCB *FieldScriptEnv_GetPlayerGridEventTCB(FieldScriptEnv *env);
FieldActorAnimProc *ScriptWork_GetActorAnimProc(ScriptWork *work);
void ScriptWork_SetActorAnimProc(ScriptWork *work, FieldActorAnimProc *proc);
void ScriptWork_SetStadiumTrainers(ScriptWork *work, StadiumTrainerEntry *trainers);
StadiumTrainerEntry *ScriptWork_GetStadiumTrainers(ScriptWork *work);
TrainerClashSlot *ScriptWork_GetTrainerState(ScriptWork *work, int index);
void FieldScriptSubEvent_ResetAll(void);
void FieldScriptSubEvent_Register(int id);
void FieldScriptSubEvent_Unregister(int id);
BOOL FieldScriptSubEvent_IsRegistered(int id);
BOOL FieldScriptSubEvent_IsRegisteredCore(int id);
// Reads a value from the script, or the value of the variable it names (IDs from 0x4000)
u16 ScriptReadAny(VM *vm, FieldScriptEnv *env);
// Reads a variable's ID from the script, and returns the variable
u16 *ScriptReadVar(VM *vm, FieldScriptEnv *env);
// Runs event before the script goes on
void ScriptWork_CallEvent(ScriptWork *work, GameEvent *event);
void ScriptWork_SetPostEvent(ScriptWork *work, GameEvent *event);
GameEvent *ScriptWork_GetEvent(ScriptWork *work);
FieldScriptSupervisor *ScriptWork_GetSupervisor(ScriptWork *work);
ScriptWork *EventScriptCall_GetWork(GameEvent *event);
ScriptWork *EventScriptCall_Replace(GameEvent *event, u16 scriptId, FieldActor *actor, HeapID heapId);
u32 ScriptWork_AddVM(ScriptWork *work, u16 zoneId, u16 scriptId);
BOOL FieldScript_VMExists(ScriptWork *work, u8 index);
void FieldScript_Run(GameSystem *gsys, ScriptWork *work, u16 scriptId, u32 featureLevel);
void UpdateScriptFieldWork(ScriptFieldWork *fieldWork, GameSystem *gsys);
ScriptFieldWork *ScriptWork_GetFieldWork(ScriptWork *work);
ScriptSubwork *ScriptWork_GetSubwork(ScriptWork *work);
u8 *ScriptWork_GetSEBitMask(ScriptWork *work);
u16 ScriptWork_GetSCRID(ScriptWork *work);
// A variable of the script (IDs from 0x8000) or saved event work (from 0x4000)
u16 *ScriptWork_GetWorkAddr(ScriptWork *work, GameData *gameData, u16 id);
u16 ScriptWork_ResolveHybridValue(ScriptWork *work, GameData *gameData, u16 value);
BOOL ScriptWork_SetWorkValue(ScriptWork *work, u16 id, u32 value);
// Waits a number of frames: UpdateWaitCounter returns TRUE once they have passed
void FieldScriptEnv_SetWaitCounter(FieldScriptEnv *env, u16 frames);
BOOL FieldScriptEnv_UpdateWaitCounter(FieldScriptEnv *env);
u32 GetScriptEnvNowPkmVoice(FieldScriptEnv *env);
void SetScriptEnvNowPkmVoice(FieldScriptEnv *env, u32 voice);
ElevatorFloor *FieldScriptEnv_GetElevatorTable(FieldScriptEnv *env);
void FieldScriptEnv_SetElevatorTable(FieldScriptEnv *env, ElevatorFloor *table);
void SetFieldScriptEnvMessageData(FieldScriptEnv *env, u32 arcId, u32 fileNo);
void FieldScriptEnv_Save(FieldScriptEnv *env);
void FieldScriptEnv_Restore(FieldScriptEnv *env);
void SetScriptEnvVMIndex(FieldScriptEnv *env, u32 index);
u8 FieldScriptEnv_GetVMIndex(FieldScriptEnv *env);
void FieldScriptEnv_AddActionCommandTask(FieldScriptEnv *env, FieldActionCommandTCB *task);
BOOL FieldScriptEnv_CheckActionCommandQueueRunning(FieldScriptEnv *env);
GameSystem *ScriptWork_GetGameSystem(ScriptWork *work);
StringBuf *ScriptWork_GetMainStringBuf(ScriptWork *work);
StringBuf *ScriptWork_GetAltStringBuf(ScriptWork *work);
void ScriptWork_SetSignFont(ScriptWork *work, Font *font);
Font *ScriptWork_GetSignFont(ScriptWork *work);
FieldActor *ScriptWork_GetParentActor(ScriptWork *work);
void ScriptWork_SetParentActor(ScriptWork *work, FieldActor *actor);
// A pointer that a command can keep its own work in while the script waits
void **ScriptWork_GetUserHeapPtr(ScriptWork *work);
void *ScriptWork_GetUserHeap(ScriptWork *work);
void ScriptWork_FreeUserHeap(ScriptWork *work);
void *ScriptWork_CreateVarCopy(ScriptWork *work);
void ScriptWork_RestoreVarCopy(ScriptWork *work, void *copy);
u16 *ScriptWork_GetLocalWork(ScriptWork *work, u16 id);
WordSet *ScriptWork_GetWordSet(ScriptWork *work);
MMSystem *GetScriptEnvActorSystem(FieldScriptEnv *env);

// No script
#define SCRIPT_ID_NONE 0xffff

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_H
