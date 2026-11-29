#ifndef POKEBW2_FIELD_ACTOR_ACTOR_PAIR_SYSTEM_H
#define POKEBW2_FIELD_ACTOR_ACTOR_PAIR_SYSTEM_H

// Overlay 12's pair_sys.c: the NPC who follows the player, such as an ally on a route. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The follower index, in FieldFollowWork and the follower's work, while nobody follows
#define FOLLOWER_INDEX_NONE 0xff

// What GameData keeps of the follower (GetFieldFollowerCfg)
struct FieldFollowWork {
    u16 heapId;
    // The follower's index, or FOLLOWER_INDEX_NONE
    u8 index;
    // The actor ID the follower had before it followed
    u8 originActorId;
    u16 objCode : 15;
    // Whether the follower stays after a map change
    u16 isPersistent : 1;
    u16 scriptId;
    // The trainer who battles alongside the player
    u16 trainerId;
};

FieldFollowWork *InitFieldFollowWork(HeapID heapId);
void FreeFieldFollowWork(FieldFollowWork *work);
// Makes the follower again after a map change, behind the player when behind is 1
void TryRespawnFollowActor(GameData *gameData, u32 behind);
void updateFollowerModel(GameData *gameData);
u16 GetNowFollowerAllyTrainerID(GameData *gameData);

// The follower's script commands
BOOL ScriptCommand_PairSystem_ActorPairSet(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PairSystem_ActorPairEnd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PairSystem_ActorPairGetTrainerID(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PairSystem_ActorPairSetMoveEnable(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_ACTOR_ACTOR_PAIR_SYSTEM_H
