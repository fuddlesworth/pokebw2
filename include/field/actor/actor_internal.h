#ifndef POKEBW2_FIELD_ACTOR_ACTOR_INTERNAL_H
#define POKEBW2_FIELD_ACTOR_ACTOR_INTERNAL_H

// The layouts of the actors and their system. Names and layouts from swan's FieldActor and FieldActorSystem
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "field/actor/actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// The functions of an actor's kind of scene node, by its config's sceneNodeType: onDelete when the actor is deleted
// or its model is changed, suspend and wakeUp around a suspension of the system
typedef struct {
    void (*onCreate)(FieldActor *actor);
    void (*update)(FieldActor *actor);
    void (*onDelete)(FieldActor *actor);
    void (*suspend)(FieldActor *actor);
    void (*wakeUp)(FieldActor *actor);
    u32 (*getBillboardActorIdx)(FieldActor *actor, u32 param);
} FieldActorSceneNodeVTable;

// Overlay 36's tables of the move codes' functions, by move code (field_actor_movedata.c's), and of the scene nodes'
// functions, by sceneNodeType (field_actor_drawdata.c's)
// The number of move codes (constants/move_codes.h)
#define MOVE_CODE_MAX 0x56
extern const FieldActorMoveCode *const ACTOR_MOVE_CODE_FUNCTION_TABLES[MOVE_CODE_MAX];
// Overlay 36's field_actor_movedata.c: the tables of the action commands' functions, by command, for the actors on the
// grid and on the rails, and the rows of commands that differ only by direction, by direction
extern const ActorActionCommandFunction *const ACTOR_ACTION_COMMAND_TABLES[];
extern const ActorActionCommandFunction *const ACTOR_ACTION_COMMAND_TABLES_RAIL[];
extern const u32 *const ACTION_COMMAND_DIRECTION_LUT[];
extern const FieldActorSceneNodeVTable *const FIELD_ACTOR_MAIN_VTABLES[];
// Overlay 36's field_rail_loader.c: the functions of the kinds of scene node that FIELD_ACTOR_MAIN_VTABLES lists
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_TWO_PATTERN;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_THREE_PATTERN;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_WALKING;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_POSITION_ONLY;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_BILLBOARD_OFFSET;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_DIRECTION_ANIM_MOVING;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_VANISH;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_THREE_FRAME;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_TWO_FRAME;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_WALK_ANIM_B;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_WALK_ANIM;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_DIRECTION_ANIM_SIZED;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_DIRECTION_ANIM_B;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_STATIC;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_DIRECTION_ANIM_3;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_DIRECTION_ANIM_1;
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_MULTI_PATTERN;
// Overlay 36's field_actor_g3dobj_draw.c: the functions of the actors drawn as a 3D model
extern const FieldActorSceneNodeVTable FIELD_ACTOR_VTABLE_G3D_OBJ;

// A position on the grid
typedef struct {
    s16 x;
    s16 y;
    s16 z;
} GPositionXYZ;

struct FieldActor {
    u32 flags;
    u32 movementFlags;
    u16 uid;
    u16 zoneId;
    u16 modelId;
    u16 moveCode;
    u16 evType;
    u16 spawnFlag;
    u16 scriptId;
    u16 defaultDirection;
    u16 faceDirection;
    u16 motionDirection;
    u16 lastFaceDirection;
    u16 lastMotionDirection;
    // The actor's user parameters 0 to 2
    u16 userParam0;
    u16 userParam1;
    u16 userParam2;
    u16 nextActionCommand;
    u16 actionCommandState;
    u16 drawStatus;
    s16 areaW;
    s16 areaH;
    GPositionXYZ defaultGPosition;
    // The position before the last move
    GPositionXYZ initGPosition;
    GPositionXYZ gPos;
    s16 pad42;
    VecFx32 wPosition;
    VecFx32 wPositionOffset;
    VecFx32 outerDrawOffset;
    VecFx32 attributeDrawOffset;
    u32 currentTileUnder;
    u32 currentTileUnderOrigY;
    u8 collisionWidth;
    u8 collisionHeight;
    s8 modelPositionOffsetX;
    s8 modelPositionOffsetY;
    s8 modelPositionOffsetZ;
    u8 shadowGroup;
    u16 padShadowGroup;
    TCB *tcb;
    MMSystem *actorSystem;
    const FieldActorMoveCode *moveCodeVTable;
    const FieldActorSceneNodeVTable *sceneNodeVTable;
    ActorPositionRail defaultRailPosition;
    u32 unkA0;
    u8 moveSubProcWork[0x10];
    u8 moveCommandWork[0x10];
    u8 billboardActorWork[0x20];
    FieldActorConfig config;
};

struct MMSystem {
    u32 flags;
    u16 actorCapacity;
    s16 actorCount;
    HeapID heapId;
    HeapID fieldHeapId;
    // The priority of the actors' tasks
    u16 taskPriority;
    u16 pad0E;
    // The lights of the reflections' billboard actors: 1, or 8 in the Infinity dungeon
    u32 reflectLights;
    ArcTool *dataArc;
    ArcTool *actorConfigArc;
    FieldActor *actorHeap;
    void *tcbManagerHeap;
    TCBManager *tcbManager;
    FieldBillboardActor *fieldBillboardActor;
    ActorG3DSystem *actorG3DSystem;
    StrengthRockSave *mmodelSave;
    GameData *gameData;
    FieldG3DMapper *g3dMapper;
    NoGridMapper *noGridMapper;
    Field *field;
    u16 *cameraAngle;
    FieldColorPostFX *colorPostFx;
    // The count of cached configs and their object codes, then the configs, from the word after the even count of codes
    u16 *actorConfigCache;
};

#endif // POKEBW2_FIELD_ACTOR_ACTOR_INTERNAL_H
