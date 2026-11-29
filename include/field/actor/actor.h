#ifndef POKEBW2_FIELD_ACTOR_ACTOR_H
#define POKEBW2_FIELD_ACTOR_ACTOR_H

#include "types.h"
#include "constants/actor_event_types.h"
#include "constants/directions.h"
#include "constants/move_codes.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/game/game_event.h"
#include "system/zone/zone_data.h"

// The UID of the player's actor
#define ACTOR_UID_PLAYER 0xff
// The actor that follows the player (MOVE_CODE_FOLLOW_PLAYER), for EventActionCall_Create
#define ACTOR_UID_FOLLOWER 0xf2

// A position on the grid of 16-unit tiles. The game copies it as 8 bytes, with a field after z
typedef struct {
    s16 x;
    s16 y;
    s16 z;
    s16 pad06;
} GridPosition;

// The resources of an object code's model
typedef struct {
    u16 resource1;
    u16 resource2;
    u16 animations[3];
} FieldActorResourceGroup;

// An object code's record in ARCID_MMODEL_TBL, from 4 bytes into the file, at the index GetIndexOfObjID returns. Names
// from swan's FieldActorConfig
typedef struct {
    u16 uid;
    u8 entityType;
    u8 sceneNodeType;
    u8 enableShadow;
    u8 footprintType;
    u8 enableReflections;
    u8 billboardSize;
    u8 spriteAtlasSize;
    u8 spriteControllerType;
    u8 gender;
    u8 collWidth;
    u8 collHeight;
    s8 wPositionOffsetX;
    s8 wPositionOffsetY;
    s8 wPositionOffsetZ;
    FieldActorResourceGroup rscIndices;
    u16 padding;
} FieldActorConfig;

// A config's billboardSize: the size of the actor's billboard in pixels, by field_actor_drawdata.c's
// ACTOR_BILLBOARD_SIZES_INT
enum {
    ACTOR_BILLBOARD_SIZE_32,
    ACTOR_BILLBOARD_SIZE_16,
    ACTOR_BILLBOARD_SIZE_64,
};

// An actor's place on a rail, from swan's ActorPositionRail. magic is ACTOR_RAIL_POSITION_SET once the place is set
typedef struct {
    u32 magic;
    RailPosition position;
} ActorPositionRail;

#define ACTOR_RAIL_POSITION_SET 0xefefefef

// An actor of a zone's entities, from which actors are created. Names and layout from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
// Field names from swan's ZoneNPCPositionGrid and ZoneNPCPositionRail.
struct ZoneNPCGridPosition {
    u16 x;
    u16 z;
    s32 y;
};

struct ZoneNPCRailPosition {
    u16 railIndex;
    u16 frontPosition;
    s16 sidePosition;
};

struct ZoneNPC {
    u16 uid;
    u16 modelId;
    u16 moveCode;
    u16 evType;
    u16 spawnFlag;
    u16 scriptId;
    u16 direction;
    // The actor's user parameters 0 to 2
    u16 userParam0;
    u16 userParam1;
    u16 userParam2;
    u16 areaW;
    u16 areaH;
    BOOL isRail;
    union {
        ZoneNPCGridPosition grid;
        ZoneNPCRailPosition rail;
    } pos;
};

// An actor's move code and its functions, called with the actor: delete before the code is changed
typedef struct {
    u32 code;
    void (*init)(FieldActor *actor);
    void (*move)(FieldActor *actor);
    void (*delete)(FieldActor *actor);
    void (*returnProc)(FieldActor *actor);
} FieldActorMoveCode;

// The saved positions of the strength boulders that were moved, in grid units, by the slots of field_actor.c's table of
// boulders. A slot without a saved position holds STRENGTH_ROCK_POSITION_NONE
#define STRENGTH_ROCK_SLOT_COUNT 80
#define STRENGTH_ROCK_POSITION_NONE 0x7fff

typedef struct {
    s16 x[STRENGTH_ROCK_SLOT_COUNT];
    s16 y[STRENGTH_ROCK_SLOT_COUNT];
    s16 z[STRENGTH_ROCK_SLOT_COUNT];
} StrengthRockSave;

// What tells one actor from another, for finding it again
typedef struct {
    u16 uid;
    u16 objCode;
    u16 zoneId;
} FieldActorIdentity;

GameEvent *CallEventPrepareResidentActorsForZoneChange(GameSystem *gsys, Field *field);
GameEventReturnCode EventPrepareResidentActors_Callback(GameEvent *event, u32 *state, void *data);
void DisableAllActorsMovement(MMSystem *mmSystem);
FieldActor *FindPlayerFieldActor(MMSystem *mmSystem);
void EnableAllActorsMovement(MMSystem *mmSystem);
// Whether the actor has finished its movement commands
BOOL IsAllActorActionCommandFinished(FieldActor *actor);
void FieldActorSystem_ClearCache(MMSystem *mmSystem);
void FieldActorSystem_DeleteAllActors(MMSystem *mmSystem);
VecFx32 *GetMModelWPositionPtr(FieldActor *actor);
s32 GetZoneNPCInfoCacheIdx(u16 zoneId);
ZoneNPC *GetZoneNPCs(EventData *eventData);
u32 GetZoneNPCsCount(EventData *eventData);
void SetZoneNPCLocation(EventData *eventData, u32 npcId, u16 direction, u16 x, s32 y, u16 z);
void SetZoneNPCMdlID(EventData *eventData, u16 npcId, u16 objCode);
void SetZoneNPCSCRID(EventData *eventData, u16 npcId, u16 scriptId);
void GetNPCMdlInfoForOBJCODE(const MMSystem *actorSystem, u16 objCode, FieldActorConfig *config);
void LoadMModelSystemInfoCache(MMSystem *mmSystem, s32 index);
// The flag that keeps an actor's face direction, which CheckSetActorFaceDirection leaves alone while it is set
#define ACTOR_FLAG_FACE_DIRECTION_LOCK 0x8
// The flag of an actor that moves on rails, which SetRailActorFlag sets
#define ACTOR_FLAG_RAIL 0x2000
void SetActorFlag(FieldActor *actor, u32 flag);
void ClearActorFlag(FieldActor *actor, u32 flag);
// The movement flag that hides an actor's shadow, which the actor terrain effects set off a shadow tile
#define ACTOR_MOVEMENT_FLAG_HIDE_SHADOW 0x8000
void SetActorMovementFlag(FieldActor *actor, u32 flag);
void ClearActorMovementFlag(FieldActor *actor, u32 flag);
void FieldActor_InvokeUpdateCallback(FieldActor *actor);
void ChangeActorDirection(FieldActor *actor, u16 dir);
void SetActorHidden(FieldActor *actor, BOOL hidden);
void FieldActor_GetGPosition(FieldActor *actor, GridPosition *pos);
u16 GetActorUID(FieldActor *actor);
u16 FieldActor_GetSCRID(FieldActor *actor);
u16 FieldActor_GetObjCode(FieldActor *actor);
// Makes the actor the one an entry describes
void FieldActor_Transplant(FieldActor *actor, const ZoneNPC *npc);
u16 GetActorMotionDirection(FieldActor *actor);
BOOL FieldActor_CheckActionCommandSet(FieldActor *actor);
void RailActorAnim_GetBillboardActorAnim(FieldActor *actor, u16 *anim, u16 *step);
void RailActorAnim_SetBillboardActorAnim(FieldActor *actor, u16 anim, u16 step);
// Sets the frame of the model's animation for a time. FALSE if the actor has no model
BOOL RailActorAnim_SyncFrameGroup(FieldActor *actor, u16 time);
// Overlay 36's field_actor_acmd.c: whether the actor is free of its action command, and field_actor_movecode_pair.c's
// setting of the field effect it hides in
BOOL FieldActionCommandTCB_CheckAnimPaused(FieldActor *actor);
void FieldActorMove_SetHideEffect(FieldActor *actor, FieldEffectTask *task);
// Overlay 36's field_actor_billboard.c: the freeing of the billboard actors' work, the flag that their load callback
// sets, their billboard system, and the change of an actor's model to another object code
void FieldBillboardActor_Exit(MMSystem *system);
u8 FieldBillboardActor_GetEntryHookFlag(FieldActor *actor);
BillboardActorSystem *FieldBillboardActor_GetBillboardActorSystem(FieldBillboardActor *billboardActor);
void FieldActor_SwapObjCode(FieldActor *actor, u16 newObjCode);
// The creation of an actor's billboard actor into *index, and its deletion
BOOL FieldBillboardActor_AddFieldActorOrReserve(FieldActor *actor, u16 *index);
void FieldBillboardActor_DeleteFieldActor(FieldActor *actor, u32 index);
// The creation of a billboard actor of an object code at a position, into out[1] with the material's flags in out[0],
// calling back once a material that has to be loaded first is there; its deletion; and the scale of an actor's
// billboard
BOOL FieldBillboardActor_AddActorPositionOrReserve(MMSystem *system, const FieldActorConfig *config, u16 *out,
                                                   VecFx32 *pos, void (*callback)(u16 index, void *data),
                                                   void *callbackData, u32 lights);
void FieldBillboardActor_DeleteActorPosition(MMSystem *system, u16 *out);
void FieldBillboardActor_GetActorSize(FieldActor *actor, u16 *scaleX, u16 *scaleY);
// Overlay 36's field_rail_loader.c: sets a flag of the actor's rail billboard work
void RailActorAnim_SetState(FieldActor *actor, BOOL value);
// The script call of an actor's script; the animation and frame of the billboard actors of object codes 0xd3 and 0xd5,
// and of 0xdd and 0xde (FALSE without a billboard actor); and whether the billboard actor of object code 0x7b or 0x176
// has run its animation, with the reset of that animation
GameEvent *CreatePlayerXActorScriptCall(GameSystem *gsys, Field *field, u32 scriptId, FieldActor *player,
                                        FieldActor *actor, HeapID heapId);
BOOL RailActorAnim_GetBillboardActorAnimTypeA(FieldActor *actor, u16 *anim, u16 *step);
BOOL RailActorAnim_GetBillboardActorAnimTypeB(FieldActor *actor, u16 *anim, u16 *step);
BOOL RailActorAnim_CheckBillboardActorReady(FieldActor *actor);
void RailActorAnim_ResetBillboardActorAnim(FieldActor *actor);
// The functions that run an action command: what to do on the first frame, each frame and at the end
typedef BOOL (*ActorActionCommandFunction)(FieldActor *actor);

// The work of a jump along the rail, which field_actor_g3dobj.c's RailActorActionCommand_InitJumpWithSe starts and
// fld_act_rail.c updates
typedef struct {
    s32 speed;
    s32 progress;
    u16 step;
    u16 phase;
    s8 dir;
    s8 timer;
    s8 drawStatus;
    s8 height;
} ActorRailJumpWork;

// Overlay 36's field_actor_g3dobj.c: the start, update and end functions of the action commands that the rail actors'
// tables in fld_act_rail.c name, and the jump along the rail that their start functions begin
BOOL RailActor_AcSetActionCommandEnd(FieldActor *actor);
BOOL RailActor_AcNextState(FieldActor *actor);
BOOL RailActor_AcFaceU(FieldActor *actor);
BOOL RailActor_AcFaceD(FieldActor *actor);
BOOL RailActor_AcFaceL(FieldActor *actor);
BOOL RailActor_AcFaceR(FieldActor *actor);
BOOL RailActor_AcWalk1(FieldActor *actor);
BOOL RailActor_AcWalkEnd(FieldActor *actor);
BOOL RailActor_AcWalkU16F0(FieldActor *actor);
BOOL RailActor_AcWalkD16F0(FieldActor *actor);
BOOL RailActor_AcWalkL16F0(FieldActor *actor);
BOOL RailActor_AcWalkR16F0(FieldActor *actor);
BOOL RailActor_AcWalkU8F0(FieldActor *actor);
BOOL RailActor_AcWalkD8F0(FieldActor *actor);
BOOL RailActor_AcWalkL8F0(FieldActor *actor);
BOOL RailActor_AcWalkR8F0(FieldActor *actor);
BOOL RailActor_AcWalkU4F0(FieldActor *actor);
BOOL RailActor_AcWalkD4F0(FieldActor *actor);
BOOL RailActor_AcWalkL4F0(FieldActor *actor);
BOOL RailActor_AcWalkR4F0(FieldActor *actor);
BOOL RailActor_AcWalkU2F0(FieldActor *actor);
BOOL RailActor_AcWalkD2F0(FieldActor *actor);
BOOL RailActor_AcWalkL2F0(FieldActor *actor);
BOOL RailActor_AcWalkR2F0(FieldActor *actor);
BOOL RailActor_AcDashU4F0(FieldActor *actor);
BOOL RailActor_AcDashD4F0(FieldActor *actor);
BOOL RailActor_AcDashL4F0(FieldActor *actor);
BOOL RailActor_AcDashR4F0(FieldActor *actor);
BOOL RailActor_AcStayWalk1(FieldActor *actor);
BOOL RailActor_AcStayWalkU32F0(FieldActor *actor);
BOOL RailActor_AcStayWalkD32F0(FieldActor *actor);
BOOL RailActor_AcStayWalkL32F0(FieldActor *actor);
BOOL RailActor_AcStayWalkR32F0(FieldActor *actor);
BOOL RailActor_AcStayWalkU16F0(FieldActor *actor);
BOOL RailActor_AcStayWalkD16F0(FieldActor *actor);
BOOL RailActor_AcStayWalkL16F0(FieldActor *actor);
BOOL RailActor_AcStayWalkR16F0(FieldActor *actor);
BOOL RailActor_AcStayWalkU8F0(FieldActor *actor);
BOOL RailActor_AcStayWalkD8F0(FieldActor *actor);
BOOL RailActor_AcStayWalkL8F0(FieldActor *actor);
BOOL RailActor_AcStayWalkR8F0(FieldActor *actor);
BOOL RailActor_AcStayWalkU2F0(FieldActor *actor);
BOOL RailActor_AcStayWalkD2F0(FieldActor *actor);
BOOL RailActor_AcStayWalkL2F0(FieldActor *actor);
BOOL RailActor_AcStayWalkR2F0(FieldActor *actor);
BOOL RailActor_AcStayWalkU4F0(FieldActor *actor);
BOOL RailActor_AcStayWalkD4F0(FieldActor *actor);
BOOL RailActor_AcStayWalkL4F0(FieldActor *actor);
BOOL RailActor_AcStayWalkR4F0(FieldActor *actor);
void RailActorActionCommand_InitJumpWithSe(FieldActor *actor, u16 dir, u32 speed, u32 timer, u16 drawStatus, s16 height,
                                           u16 step);
// Also field_actor_g3dobj.c's: the freeing of the actors' 3D system, their 3D object system, the creation and deletion
// of an actor's 3D object, the tile under a rail position, and the direction an actor on the rails faces for a camera
// angle
void FieldActorG3DSystem_Delete(MMSystem *system);
FieldG3DObjSystem *FieldActor_GetG3DObjSystem(FieldActor *actor);
u16 FieldActorG3DSystem_AddObj(FieldActor *actor);
void FieldActorG3DSystem_DelObj(FieldActor *actor, u16 objIdx);
u32 RailActor_GetLocationAttribute(FieldActor *actor, const RailPosition *pos);
u8 RailActor_GetDirectionByAngle(FieldActor *actor, int angle);
// The unit vector of a direction along the actor's rail
void RailActor_GetDrawOffsetByDirection(FieldActor *actor, u32 dir, VecFx16 *dest);
void RailActor_GetDrawOffset(FieldActor *actor, VecFx16 *dest);
// The actor's rail position, the one a step ahead of it, and the one a step in a direction, FALSE if there is none
void GetActorRailPosition(FieldActor *actor, RailPosition *position);
BOOL RailActor_GetFrontLocation(FieldActor *actor, RailPosition *position);
BOOL GetActorRailPositionForDirection(FieldActor *actor, u16 dir, RailPosition *position);
// Overlay 36's field_actor_rail.c: the actor's position as its rail unit holds it, the unit's step, the collision flags
// of a step in a direction (1 off the rails, 2 a blocked tile, 4 another actor), the first actor on a rail position
// other than exclude, and the change of the actor's grid position to the one a step ahead
void RailActor_GetNowLocation(FieldActor *actor, RailPosition *position);
void RailActor_UpdateRailWork(FieldActor *actor);
void RailActor_SetMoveRequest(FieldActor *actor, u16 dir, u32 speed);
u32 RailActor_GetHitBitsDirectionNoAttribute(FieldActor *actor, u16 dir);
u32 RailActor_GetHitBitsDirection(FieldActor *actor, u16 dir, u32 *tile);
FieldActor *FindActorByRailPositionExcluding(MMSystem *system, const RailPosition *position, BOOL checkInit,
                                             FieldActor *exclude);
void RailActor_SetGridPositionByDirection(FieldActor *actor, u16 dir);
// The move codes of the rail actors (0x45 to 0x54): their init, move, delete and recover functions; the waits turn to
// a random direction of a set of DIRECTION_LISTS, the walks step to one, and the patrol walks back and forth
void RailActor_StayInit(FieldActor *actor);
void RailActor_StayMove(FieldActor *actor);
void RailActor_StayDelete(FieldActor *actor);
void RailActor_Recover(FieldActor *actor);
void RailActor_WaitInitAll(FieldActor *actor);
void RailActor_WaitInitUpLeft(FieldActor *actor);
void RailActor_WaitInitUpRight(FieldActor *actor);
void RailActor_WaitInitDownLeft(FieldActor *actor);
void RailActor_WaitInitDownRight(FieldActor *actor);
void RailActor_WaitInitUpDownLeft(FieldActor *actor);
void RailActor_WaitInitUpDownRight(FieldActor *actor);
void RailActor_WaitInitUpLeftRight(FieldActor *actor);
void RailActor_WaitInitDownLeftRight(FieldActor *actor);
void RailActor_WaitInitUpDown(FieldActor *actor);
void RailActor_WaitInitLeftRight(FieldActor *actor);
void RailActor_WaitMove(FieldActor *actor);
void RailActor_WaitDelete(FieldActor *actor);
void RailActor_WalkInitAll(FieldActor *actor);
void RailActor_WalkInitUpDown(FieldActor *actor);
void RailActor_WalkMove(FieldActor *actor);
void RailActor_WalkDelete(FieldActor *actor);
void RailActor_PatrolInit(FieldActor *actor);
void RailActor_PatrolMove(FieldActor *actor);
void RailActor_PatrolDelete(FieldActor *actor);
// Overlay 36's rail_data_handle.c: clears the rail data to no points, with the curves' and cameras' function tables
void RailDataHandle_Reset(RailDataHandle *handle);
u32 GetIndexOfObjID(u16 objCode);

void FieldActor_SetShadowGroup(FieldActor *actor, u32 group);
u16 GetActorFaceDirection(FieldActor *actor);
void CheckSetActorFaceDirection(FieldActor *actor, u16 dir);
void DisableActorMovement(FieldActor *actor);
void EnableActorMovement(FieldActor *actor);
void DeleteActor(FieldActor *actor);
// The actor's current movement command
u16 FieldActor_GetActionCommand(FieldActor *actor);
void FieldActor_UpdateBlInfoForNewObjCode(FieldActor *actor, u16 objCode);
void SetActorGPositionX(FieldActor *actor, s16 x);
void SetActorGPositionZ(FieldActor *actor, s16 z);
// Whether the actor has flag 4, and setting or clearing flag 0x80 (set when the value is not TRUE)
BOOL IsActorHidden(FieldActor *actor);
void SetActorCollisionEnabled(FieldActor *actor, BOOL value);
// Ends the actor's movement command
void FieldActor_FreeActionCommand(FieldActor *actor);
s16 GetGPositionX(FieldActor *actor);
s16 GetGPositionZ(FieldActor *actor);
void SetActorGPosition(FieldActor *actor, s16 x, s16 y, s16 z, u16 dir);
void SetActorMotionDirection(FieldActor *actor, u16 dir);
void ChangeActorMoveCodeSequence(FieldActor *actor, u16 moveCode);
MMSystem *GetActorMModelSystem(FieldActor *actor);
FieldG3DMapper *GetMMSystemG3DMapper(MMSystem *system);
BOOL GetTerrainAtPositionByActor(FieldActor *actor, const VecFx32 *position, MapTerrainBuf *terrain);
Field *GetMMSystemField(MMSystem *mmSystem);
// The movement command of a direction in the row of a table that has the command
u16 GetActionCommandForDirection(u16 dir, u16 actionCommand);
// The collision flags of the tile next to the actor in a direction
u32 ActorRouteCollCheckOneTileInDirection(FieldActor *actor, u16 dir);
// Starts a movement command
void FieldActor_SetLocalActionCommand(FieldActor *actor, u16 actionCommand);
// Starts the movement command of a direction, as GetActionCommandForDirection finds it for acmd: the move codes hold
// the command in a u32, which the call narrows again
static inline void StartDirectionActionCommand(FieldActor *actor, u32 dir, u32 actionCommand) {
    u32 result = GetActionCommandForDirection(dir, actionCommand);

    FieldActor_SetLocalActionCommand(actor, result);
}
void FieldActor_SetActionCommand(FieldActor *actor, u16 actionCommand);
BOOL FieldActor_EndActionCommand(FieldActor *actor);
// Whether the actor's movement command has finished
BOOL FieldActionCommandTCB_Update(FieldActor *actor);
// Set movement flag 0x10, clear it, and clear flag 0x40
void FieldActor_SetMoving(FieldActor *actor);
void FieldActor_ClearMoving(FieldActor *actor);
void FieldActor_ClearMoveEnd(FieldActor *actor);
// Gives the actor a move code of its own functions
void FieldActor_SetMoveCodeFuncs(FieldActor *actor, const FieldActorMoveCode *moveCode);
u16 GetActorZoneID(FieldActor *actor);
BOOL IsActorFlag16(FieldActor *actor);
// Steps through the system's actors from *index, returning TRUE with the next one in *actor
BOOL NextActor(const MMSystem *mmSystem, FieldActor **actor, u32 *index);
FieldActor *CreateNewActorByEntityNoWKOBJCODE(MMSystem *mmSystem, const ZoneNPC *npc, u32 zoneId);
// Sets a ZoneNPC's position on the grid
void ZoneNPC_SetGridPosition(ZoneNPC *npc, u16 x, u16 z, s32 y);
// The actor's user parameters 0 to 2
u16 GetActorUserParam(FieldActor *actor, u32 index);
void SetActorUserParam(FieldActor *actor, u16 value, u32 index);
void SetActorSCRID(FieldActor *actor, u16 scriptId);
void SetActorWPositionAll(FieldActor *actor, const VecFx32 *pos, u16 dir);
FieldActor *CreateNewActorByParam(MMSystem *mmSystem, s16 x, s16 z, u16 dir, u16 id, u16 objCode, u16 moveCode,
                                  u32 zoneId);
void CopyActorWPosition(FieldActor *actor, VecFx32 *dest);
// The position with every offset added
void CopyActorPositionAllAdd(FieldActor *actor, VecFx32 *dest);
void SetActorWPositionValue(FieldActor *actor, const VecFx32 *pos);
// The actor with an ID, or NULL
FieldActor *FindFieldActor(MMSystem *mmSystem, u16 id);
FieldActor *FindActorByMoveCode(MMSystem *mmSystem, u16 code);
// The other Trainer of a double battle pair
FieldActor *FindPairedTrainerActor(FieldActor *actor);
// Moves grid coordinates or a position by a distance in a direction
void AdjusGridXZByDirection(u32 dir, s16 *x, s16 *z, s16 distance);
void ExpandVecInGridDirection(u16 dir, VecFx32 *pos, fx32 distance);
// An actor's draw status, which picks the animation of its model: a billboard actor shows animation status * 4 + its
// direction, or status + 30 from DRAW_STATUS_ANIM_10 on for the models that have one animation for all directions. The
// walking models stand still, and walk at the frames a tile that the names give; DRAW_STATUS_ANIM_10, 11 and 12 are
// their runs at 4, 6 and 2 frames a tile. Other models give the numbered ones their own animations, which the action
// commands that wait for an animation to end play
enum {
    DRAW_STATUS_STOP,
    DRAW_STATUS_WALK_32F,
    DRAW_STATUS_WALK_16F,
    DRAW_STATUS_WALK_8F,
    DRAW_STATUS_WALK_4F,
    DRAW_STATUS_WALK_2F,
    DRAW_STATUS_WALK_6F,
    DRAW_STATUS_WALK_3F,
    DRAW_STATUS_WALK_7F,
    DRAW_STATUS_WALK_12F,
    DRAW_STATUS_ANIM_10,
    DRAW_STATUS_ANIM_11,
    DRAW_STATUS_ANIM_12,
    DRAW_STATUS_ANIM_13,
};
void FieldActor_SetDrawStatus(FieldActor *actor, u32 value);
// Actor flag 0x4000, which hides the actor's reflection (fldeff_reflect.c), as fishing does
void SetActorReflectionHidden(FieldActor *actor, u32 value);
// Sets x and z to the center of a tile, leaving y
void ConvGXZToVector(s16 x, s16 z, VecFx32 *pos);
void SpawnAllZoneNPCs(MMSystem *mmSystem, ZoneNPC *npcs, s32 zoneId, u32 count, EventWork *eventWork);

BOOL FieldActor_CheckActionCommandEnd(FieldActor *actor);
FieldActorMatColorPreset *FieldActorMatColorPreset_Create(HeapID heapId);
void FieldActorMatColorPreset_Free(FieldActorMatColorPreset *preset);
void FieldActorMatColorPreset_Load(FieldActorMatColorPreset *preset, u32 presetId);
void FieldActorMatColorPreset_Apply(FieldActorMatColorPreset *preset, BillboardActorScene *scene);
void FieldActorSystem_AttachField(MMSystem *system, HeapID heapId, GameData *gameData, Field *field,
                                  FieldG3DMapper *mapper, NoGridMapper *noGridMapper, FieldColorPostFX *colorPostFx);
void FieldActorSystem_InitBillboardActor(MMSystem *system, BillboardActorSystem *billboardActor, u32 count);
void FieldActorSystem_LoadCachedBillboardActor(MMSystem *system);
void FieldActorSystem_LoadStaticBillboardActor(MMSystem *system, u16 objCode);
void FieldActorSystem_Update(MMSystem *system);
void FieldActorSystem_FinishAsyncMatLoad(MMSystem *system);
void FieldActorSystem_FinishAsyncMatLoadSafe(MMSystem *system);
BOOL FieldActorSystem_IsAsyncLoadPending(MMSystem *system);
void FieldActorSystem_SuspendAllActors(MMSystem *system);
void DeleteAllActors(MMSystem *system);
void FieldActorG3DSystem_Create(MMSystem *system, FieldG3DObjSystem *g3dObjSystem);
void FieldActorSystem_DetachField(MMSystem *system);
void FieldActorSystem_InitDraw(MMSystem *system, u16 *cameraAngle);
void FieldActorSystem_WakeUpAllActors(MMSystem *system);
void FieldActorSystem_SetShadowsEnabled(MMSystem *system, BOOL flag);

BOOL CheckActorFlag(FieldActor *actor, u32 flag);
u32 GetActorMovementFlags(FieldActor *actor);
BOOL CheckActorMovementFlag(FieldActor *actor, u32 flag);
u16 GetActorMoveCode(FieldActor *actor);
s16 GetActorWalkAreaW(FieldActor *actor);
s16 GetActorWalkAreaH(FieldActor *actor);
// The work of the actor's move code, which each move code lays out its own way (ActorPositionRail for the rail
// ones), as it is or cleared to a size
void *GetNPCRailPositionPtrAddr(FieldActor *actor);
// The rail unit that moves the actor along the rails
RailUnit *FieldActor_GetRailUnit(FieldActor *actor);
void *ClearActorPositionBlock(FieldActor *actor, u32 size);
// Call the move code's unk4 and unk8 functions
void FieldActor_CallMoveInitProc(FieldActor *actor);
void FieldActor_CallMoveProc(FieldActor *actor);
void SetCachedTileUnderActor(FieldActor *actor, u32 tileType);
void SetCachedOrigYTileUnderActor(FieldActor *actor, u32 tileType);
u32 GetCachedTileUnderActor(FieldActor *actor);
u32 GetCachedOrigYTileUnderActor(FieldActor *actor);
s16 GetActorDefaultGPositionX(FieldActor *actor);
s16 GetActorDefaultGPositionZ(FieldActor *actor);
s16 FieldActor_GetInitGPositionX(FieldActor *actor);
void SetActorInitialGPositionX(FieldActor *actor, s16 x);
s16 FieldActor_GetInitGPositionY(FieldActor *actor);
void SetActorInitialGPositionY(FieldActor *actor, s16 y);
s16 FieldActor_GetInitGPositionZ(FieldActor *actor);
void SetActorInitialGPositionZ(FieldActor *actor, s16 z);
void adjustXPosition(FieldActor *actor, s16 dx);
s16 FieldActor_GetGPositionY(FieldActor *actor);
void SetActorGPositionY(FieldActor *actor, s16 y);
void adjustYPosition(FieldActor *actor, s16 dz);
fx32 GetActorPositionY(FieldActor *actor);
void FieldActor_SetAttributeDrawOffset(FieldActor *actor, const VecFx32 *offset);
u8 GetActorCollWidth(FieldActor *actor);
u8 GetActorCollHeight(FieldActor *actor);
BOOL FieldActorSystem_AreShadowsEnabled(MMSystem *system);
u32 CheckActorMMSystemFlag(FieldActor *actor, u32 flag);
// Sets movement flag 0x20
void FieldActor_SetMoveStart(FieldActor *actor);
BOOL IsActorMovementDisabled(FieldActor *actor);
BOOL FieldActor_IsDrawReady(FieldActor *actor);
BOOL FieldActor_IsHeightCalculationDisabled(FieldActor *actor);
// Sets or clears movement flag 0x40000, and whether it is set
void FieldActor_SetSplashed(FieldActor *actor, BOOL value);
BOOL FieldActor_IsSplashed(FieldActor *actor);
BOOL FieldActor_CheckStatusBitAttributeOffsetOff(FieldActor *actor);
void FieldActor_SetReflectingFlag(FieldActor *actor, BOOL value);
BOOL FieldActor_CheckReflectingFlag(FieldActor *actor);
BOOL FieldActor_IsMapAttributeDisabled(FieldActor *actor);
BOOL FieldActor_IsLandingDustDisabled(FieldActor *actor);
const FieldActorConfig *GetActorMdlInfo(FieldActor *actor);
u32 CheckMMSystemFlag(MMSystem *system, u32 flag);
// Resets a strength boulder's saved position in a zone
void ResetStrengthRockSaveDataPosition(MMSystem *system, u16 zoneId, u16 uid);
void FieldActionCommandTCB_RunCmds(FieldActor *actor);
// Overlay 36's field_actor_acmd.c: moves the actor's billboard to the actor's position
void FieldActionCommandSyncBillboardPosition(FieldActor *actor);
// Overlay 36's field_actor_evtype.c: runs the init function of the actor's event type, and whether both checks of the
// type pass
void FieldActorMovecode_InitEventTypeProcThunk(FieldActor *actor);
BOOL FieldActorMovecode_UpdateEventTypeProc(FieldActor *actor);
void SetActorInitedPositionRail(FieldActor *actor, const RailPosition *position);

// What the terrain effects of an actor look at
typedef struct {
    u32 tileTypeOrigY;
    u32 tileType;
    u16 tileClassOrigY;
    u16 tileClass;
    u16 tileFlagsOrigY;
    u16 tileFlags;
    const FieldActorConfig *config;
    FieldEffects *effects;
    u8 season;
} ActorTerrainEffectParam;

// Overlay 12's field_actor_tool.c
void FieldActor_InitMoveProcGrid(FieldActor *actor);
void FieldActor_UpdateMoveProcGrid(FieldActor *actor);
void ActorTerrainEffect_ApplyAll(FieldActor *actor);
// The collision flags at a grid position, with the world position's y: the position is outside the actor's walk area,
// the way there is blocked, another actor stands there, its height is too far from y or the map has none there, and
// it is out of the map's bounds
#define ACTOR_COLL_WALK_AREA 0x1
#define ACTOR_COLL_BLOCKED 0x2
#define ACTOR_COLL_ACTOR 0x4
#define ACTOR_COLL_HEIGHT 0x8
#define ACTOR_COLL_OUT_OF_BOUNDS 0x10
u32 ActorRouteCollCheckCore(FieldActor *actor, const VecFx32 *position, s16 x, s16 y, s16 z, u16 dir);
u32 ActorRouteCollCheck(FieldActor *actor, s16 x, s16 y, s16 z, u16 dir);
BOOL CheckActorNewPositionOtherActorCollision(const FieldActor *actor, s16 x, s16 y, s16 z);
BOOL CheckActorVolumeOverGPosition(FieldActor *actor, s16 x, s16 z, BOOL checkInit);
BOOL IsGPositionOutsideActorWalkArea(FieldActor *actor, s16 x, s16 z);
BOOL CheckBlockedCollPathToPosition(FieldActor *actor, u16 dir, VecFx32 position);
BOOL GetTileTypeAtPositionByActor(FieldActor *actor, const VecFx32 *position, u32 *tileType);
BOOL GetHeightFromMap(FieldActor *actor, const VecFx32 *position, fx32 *height);
void FieldActor_StepGPositionInDirection(FieldActor *actor, u16 dir);
void SetActorInitialGPositionToNowGPosition(FieldActor *actor);
u32 FieldActor_GetTileTypeInDirection(FieldActor *actor, u16 dir);
void FieldActor_AddWPosition(FieldActor *actor, const VecFx32 *offset);
void FieldActor_MoveWPositionInDirection(FieldActor *actor, u16 dir, fx32 distance);
BOOL CheckRecalcActorY(FieldActor *actor);
BOOL FieldActor_CacheTerrainInfo(FieldActor *actor);
// Whether the player is within 17 tiles of the actor on both axes
BOOL FieldActor_IsNearPlayer(FieldActor *actor);
void SetRailActorFlag(FieldActor *actor);
void InitRailActor(FieldActor *actor, const ZoneNPC *npc);
void SetActorInitPositionRail(FieldActor *actor, const RailPosition *position);
BOOL FieldActor_CanRunMoveProc(FieldActor *actor);
void FieldActor_RecalcHeightIfError(FieldActor *actor);
void FieldActor_CacheTerrainIfError(FieldActor *actor);
void FieldActor_ProcPendingMoveStart(FieldActor *actor);
void FieldActor_ProcMoveStartEffects(FieldActor *actor);
void FieldActor_ProcMoveEndEffects(FieldActor *actor);
void ActorTerrainEffect_InitParam(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_ApplyOnSet(FieldActor *actor);
void ActorTerrainEffect_ApplyJumpStart(FieldActor *actor);
void ActorTerrainEffect_ApplyMoveEnd(FieldActor *actor);
void ActorTerrainEffect_ApplyJumpEnd(FieldActor *actor);
void ActorTerrainEffect_DeepSand(FieldActor *actor, ActorTerrainEffectParam *param);
u32 ActorTerrainEffect_GetGrassKind(u32 tileClass, u8 season);
void ActorTerrainEffect_GrassStill(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_TallGrass(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_TallGrassUp(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_TallGrassLanding(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_Footmark(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_FallenLeaves(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_Splash(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_SplashOrSwamp(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_ClearSplash(FieldActor *actor, ActorTerrainEffectParam *param);
BOOL ActorTerrainEffect_IsShadowEnabled(FieldActor *actor, ActorTerrainEffectParam *param);
BOOL ActorTerrainEffect_IsShadowTile(ActorTerrainEffectParam *param);
void ActorTerrainEffect_AddShadow(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_UpdateShadowVisible(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_LandingDust(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_RippleOrigY(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_Ripple(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_Reflection(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_UpdateReflection(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_ElectricField(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_None(FieldActor *actor, ActorTerrainEffectParam *param);
void ActorTerrainEffect_Shadow(FieldActor *actor, ActorTerrainEffectParam *param);
void FieldActor_StopActionCommandWalkCodes(FieldActor *actor);
BOOL GetActorInitPositionRail(FieldActor *actor, RailPosition *position);

// Overlay 12's field_actor.c
MMSystem *FieldActorSystem_Create(HeapID heapId, u32 capacity, StrengthRockSave *save);
void FieldActorSystem_Free(MMSystem *system);
// Updates until the materials have loaded
void FieldActorSystem_ForceFullSync(MMSystem *system);
// Creates the actor of the entity with an ID, if it is spawned
FieldActor *SpawnZoneNPCByUID(MMSystem *mmSystem, ZoneNPC *npcs, s32 zoneId, u32 count, EventWork *eventWork, u16 uid);
u16 GetActorLimit(const MMSystem *system);
// The base priority of the actors' tasks
u16 FieldActorSystem_GetTaskPriority(MMSystem *system);
HeapID FieldActorSystem_GetFieldHeapID(MMSystem *system);
TCBManager *GetMMSystemTCBManager(MMSystem *system);
ArcTool *GetMMSystemDataArcHandle(MMSystem *system);
void FieldActorSystem_BindFieldBillboardActor(MMSystem *system, FieldBillboardActor *fieldBillboardActor);
FieldBillboardActor *FieldActorSystem_GetFieldBillboardActor(MMSystem *system);
void FieldActorSystem_BindActorG3DSystem(MMSystem *system, ActorG3DSystem *actorG3DSystem);
ActorG3DSystem *FieldActorSystem_GetActorG3DSystem(MMSystem *system);
NoGridMapper *FieldActorSystem_GetNoGridMapper(MMSystem *system);
// The camera angle that FieldActorSystem_InitDraw set, or 0
u16 FieldActorSystem_GetCameraAngle(MMSystem *system);
// The lights that fldeff_reflect.c gives the reflections' billboard actors
u32 FieldActorSystem_GetReflectLights(MMSystem *system);
void FieldActorSystem_SetReflectLights(MMSystem *system, u32 value);
// The number of event types (constants/actor_event_types.h), by which field_actor_evtype.c's tables go
#define ACTOR_EVENT_TYPE_MAX 21
void SetActorEvType(FieldActor *actor, u16 evType);
u16 GetActorEvType(FieldActor *actor);
u16 GetActorSpawnFlag(FieldActor *actor);
u32 GetDefaultActorDirection(FieldActor *actor);
void SetActorFaceDirection(FieldActor *actor, u16 dir);
// The direction the actor faced before
u16 GetActorLastFaceDirection(FieldActor *actor);
void SetActorAreaW(FieldActor *actor, s16 w);
void SetActorAreaH(FieldActor *actor, s16 h);
u16 FieldActor_GetDrawStatus(FieldActor *actor);
// Work areas of the actor, cleared to a size and returned
void *FieldActor_InitMoveSubProcWork(FieldActor *actor, u32 size);
void *FieldActor_GetMoveSubProcWork(FieldActor *actor);
void *FieldActor_InitMoveCommandWork(FieldActor *actor, u32 size);
void *FieldActor_GetMoveCommandWork(FieldActor *actor);
void *FieldActor_ResetBillboardActorWork(FieldActor *actor, u32 size);
void *FieldActor_GetBillboardActorWorkPtr(FieldActor *actor);
u32 FieldActor_GetBillboardActorIdx(FieldActor *actor, u32 param);
void SetNextActorActionCommand(FieldActor *actor, u16 actionCommand);
// The state of the actor's movement command
void FieldActor_SetActionCommandState(FieldActor *actor, u16 state);
void FieldActor_NextActionCommandState(FieldActor *actor);
u16 FieldActor_GetActionCommandState(FieldActor *actor);
void GetActorInitGPosition(FieldActor *actor, GridPosition *pos);
void adjustZPosition(FieldActor *actor, s16 dy);
void CopyActorWPositionOffset(FieldActor *actor, VecFx32 *dest);
void SetActorWPositionOffset(FieldActor *actor, const VecFx32 *offset);
void FieldActor_GetOuterDrawOffset(FieldActor *actor, VecFx32 *dest);
void FieldActor_SetOuterDrawOffset(FieldActor *actor, const VecFx32 *value);
void FieldActor_GetAttributeDrawOffset(FieldActor *actor, VecFx32 *dest);
FieldBillboardActor *FieldActor_GetFieldBillboardActor(FieldActor *actor);
// The model's position offset of the actor's config
void CopyActorPositionOffset(FieldActor *actor, VecFx32 *offset);
void FieldActorSystem_SetDrawInited(MMSystem *system, BOOL flag);
// Whether the actor exists
BOOL FieldActor_IsInUse(FieldActor *actor);
BOOL FieldActor_IsDrawCreated(FieldActor *actor);
BOOL IsActorReflectionHidden(FieldActor *actor);
void SetActorFlag8000(FieldActor *actor, BOOL value);
// Whether actor flag 0x100, which SetActorFlag256 sets, is clear
BOOL IsActorFlag256Clear(FieldActor *actor);
void SetActorFlag256(FieldActor *actor, BOOL value);
void SetActorFlag32(FieldActor *actor, BOOL value);
void FieldActor_SetHeightCalculationDisabled(FieldActor *actor, BOOL disabled);
void FieldActor_SetIgnoreDisableAll(FieldActor *actor, BOOL value);
void FieldActor_SetMapAttributeDisabled(FieldActor *actor, BOOL value);
void FieldActor_SetMoveBitAttributeEffectOff(FieldActor *actor, BOOL value);
void FieldActor_SetLandingDustDisabled(FieldActor *actor, BOOL value);
u8 FieldActor_GetShadowGroup(FieldActor *actor);
void FieldActor_SetForceOffShadow(FieldActor *actor, BOOL value);
FieldActor *GetFirstActorOnGPosition(MMSystem *system, s16 x, s16 z, BOOL checkInit);
// The first actor over a grid position whose height is within maxHeightDiff of y, other than exclude
FieldActor *FindActorByGPosition(MMSystem *system, s16 x, s16 z, fx32 y, fx32 maxHeightDiff, BOOL checkInit);
FieldActor *FindActorByGPosition_(MMSystem *system, s16 x, s16 z, fx32 y, fx32 maxHeightDiff, BOOL checkInit,
                                  FieldActor *exclude);
// The first actor on a rail position
FieldActor *FindActorByRailPosition(MMSystem *system, const RailPosition *position, BOOL checkInit);
// Whether another actor has the object code
BOOL FieldActor_CheckObjCodeShared(FieldActor *actor, u16 objCode);
void ChangeActorUID(FieldActor *actor, u16 uid);
void FieldActor_GetIdentity(FieldActor *actor, FieldActorIdentity *identity);
BOOL FieldActor_CheckIdentity(FieldActor *actor, const FieldActorIdentity *identity);
void GetMMSystemMdlInfoCacheEntry(MMSystem *system, u32 index, FieldActorConfig *config);
u16 GetMMSystemMdlInfoCacheEntryCount(MMSystem *system);
const FieldActorResourceGroup *GetNPCMdlInfoG2DRscGroup(const FieldActorConfig *config);
const FieldActorResourceGroup *GetNPCMdlInfoG3DRscGroup(const FieldActorConfig *config);
// The object code that an object code stands for, through the work values of WKOBJCODE00 and on
u16 ResolvePossibleWKOBJCODE(EventWork *eventWork, u16 objCode);
// How a Trainer looks for the player: two of the event types, as EvType_GetSightType gives them
enum {
    TRAINER_SIGHT_FACING = ACTOR_EVENT_TYPE_TRAINER,
    TRAINER_SIGHT_ALL_DIRS = ACTOR_EVENT_TYPE_TRAINER_ALL_DIRS,
};
// How an actor of the event type looks for the player: the types that see only the way they face give
// TRAINER_SIGHT_FACING, and the others their own type, of which TRAINER_SIGHT_ALL_DIRS looks every way
u16 EvType_GetSightType(u16 type);
void MoveCodeNone_Init(FieldActor *actor);
void MoveCodeNone_Move(FieldActor *actor);
void MoveCodeNone_Delete(FieldActor *actor);
void MoveCodeNone_Return(FieldActor *actor);
// The size of the strength boulders' save, and its initialization
u32 StrengthRockSave_GetSize(void);
void StrengthRockSave_Init(StrengthRockSave *save);
// Saves the position of the actor's boulder
void SaveActorStrengthRockPosition(FieldActor *actor);
// The count of boulders with a saved position
u32 CountMovedStrengthRocks(MMSystem *system);
// Sets a ZoneNPC's position on a rail
void ZoneNPC_SetRailPosition(ZoneNPC *npc, u16 railIndex, u16 frontPosition, u16 sidePosition);

// Overlay 36's functions that field_actor.c calls
void FieldActionCommandTCB_DeleteDrawSystem(MMSystem *system);
void FieldActionCommandTCB_DrawIfInitialized(FieldActor *actor);
void FieldActorSystem_UpdateResourceLoader(MMSystem *system);
void RailActor_InitMove(FieldActor *actor);
void RailActor_UpdateMove(FieldActor *actor);

#endif // POKEBW2_FIELD_ACTOR_ACTOR_H
