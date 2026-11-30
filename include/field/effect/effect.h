#ifndef POKEBW2_FIELD_EFFECT_EFFECT_H
#define POKEBW2_FIELD_EFFECT_EFFECT_H

// Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "struct_decls.h"

BillboardActorSystem *Field_GetEffectBillboardActor(Field *field);
BillboardActorSystem *Field_GetWildEffectBillboardActor(Field *field);
// The saving icon, and showing, hiding and freeing it
FieldSaveAnim *FieldSaveAnim_Create(HeapID heapId, Field *field);
void FieldSaveAnim_Start(FieldSaveAnim *effect);
void FieldSaveAnim_Stop(FieldSaveAnim *effect);
void FieldSaveAnim_Delete(FieldSaveAnim *effect);

// fldeff_emotion_bubble.c: an emotion bubble over an actor's head, by kind: "!", "?", a music note and "...", which has
// no sound
enum {
    EMOTION_BUBBLE_EXCLAMATION,
    EMOTION_BUBBLE_QUESTION,
    EMOTION_BUBBLE_NOTE,
    EMOTION_BUBBLE_ELLIPSIS,
    EMOTION_BUBBLE_KIND_COUNT,
};
// playSE plays the bubble's sound. The first function's bubble stays when it is done, until its owner ends it, and
// the second's ends itself. Then whether a bubble is done, which a NULL one is
FieldEffectTask *FieldEffectEmotionBubble_SetActor(FieldEffects *effects, FieldActor *actor, u32 kind, BOOL playSE);
FieldEffectTask *FieldEffectEmotionBubble_StartHeld(FieldEffects *effects, FieldActor *actor, u32 kind, BOOL playSE);
BOOL FieldEffectEmotionBubble_IsFinished(FieldEffectTask *task);
// Chargestone Cave's stones (field_gimmick_d06.c): the effect over a stone at pos for actor, and the one at a mark
// at pos. Then lighting a stone's effect, starting and the state of its other animation, and stopping a mark's
FieldEffectTask *StoneTask_StartFollow(FieldEffects *effects, const VecFx32 *pos, FieldActor *actor);
FieldEffectTask *StoneTask_StartPulse(FieldEffects *effects, const VecFx32 *pos);
void StoneTask_FollowFreezeLoop(FieldEffectTask *task);
void StoneTask_FollowStartEnding(FieldEffectTask *task);
u8 StoneTask_FollowIsEnded(FieldEffectTask *task);
void StoneTask_PulseTrigger(FieldEffectTask *task);
// Break the rock in front of an actor with Rock Smash
void FieldEffectRockSmash_Start(FieldActor *actor, FieldEffects *effects);
// The ripples of a fishing line cast in dir from pos, and how fast they play
FieldEffectTask *FieldEffectFishing_Start(FieldEffects *effects, const VecFx32 *pos, u32 dir, u32 sameHeight);
void FieldEffectFishing_SetAnimSpeed(FieldEffectTask *task, u16 speed);
// The festival's sparkles: start their task, show one at pos, hide one or all, and whether one shows and its value
FieldEffectTask *FieldEffectFunfestSparkle_Start(FieldEffects *effects);
void FieldEffectFunfestSparkle_Show(FieldEffectTask *task, u8 idx, u16 value, const VecFx32 *pos);
void FieldEffectFunfestSparkle_Hide(FieldEffectTask *task, u8 idx);
void FieldEffectFunfestSparkle_HideAll(FieldEffectTask *task);
u16 FieldEffectFunfestSparkle_IsShown(FieldEffectTask *task, u8 idx);
u16 FieldEffectFunfestSparkle_GetValue(FieldEffectTask *task, u8 idx);
// The field effect of a phenomenon, which fldeff_encount.c plays
FieldEffectTask *EncounterTask_Start(EncounterSystem *system, FieldEffects *effects, u16 x, u16 z, fx32 height,
                                     u32 kind);
// Pause and hide a phenomenon
void EncounterTask_SetPaused(FieldEffectTask *task, BOOL paused);
void EncounterTask_SetDrawHidden(FieldEffectTask *task, BOOL hidden);
// The effects that actors make on the terrain
void FieldEffectShadow_Start(FieldActor *actor, FieldEffects *effects);
// The dust of an actor landing
void FieldEffectDust_Start(FieldActor *actor, FieldEffects *effects);
// The dust in front of an actor
void FieldEffectDust_StartFacing(FieldActor *actor, FieldEffects *effects);
void GrassTask_Start(FieldEffects *effects, FieldActor *actor, BOOL animate, int kind);
// fldeff_footmark.c: the marks an actor leaves, by kind: footprints in sand and snow, the tracks of actors whose
// footprint type is 2 in sand and snow, and tracks in deep sand. Tracks turn with the actor. The actor's map
// attributes pass FOOTMARK_KIND_COUNT for no mark
enum {
    FOOTMARK_KIND_SAND,
    FOOTMARK_KIND_SAND_TRACKS,
    FOOTMARK_KIND_SNOW,
    FOOTMARK_KIND_SNOW_TRACKS,
    FOOTMARK_KIND_DEEP_SAND_TRACKS,
    FOOTMARK_KIND_COUNT,
};
void Footmark_SetActor(FieldActor *actor, FieldEffects *effects, u32 kind);
// fldeff_reflect.c: an actor's reflection, by kind: in water, whose width swings, and in a mirror floor or ice, which
// stays still
enum {
    REFLECT_KIND_WATER = 1,
    REFLECT_KIND_MIRROR,
};
void ReflectTask_SetActor(MMSystem *system, FieldActor *actor, FieldEffects *effects, u32 kind);
void FieldEffectRipple_Start(FieldEffects *effects, FieldActor *actor, u32 big, u32 atInit);
void FieldEffectSplash_AddModel(FieldEffects *effects, FieldActor *actor);
void D06Electric_StartSpark(FieldActor *actor, FieldEffects *effects);
void FieldEffectLeaves_Start(FieldEffects *effects, FieldActor *actor);

// field_effect.c: the effects a map has loaded, by ID, and the tasks that play them. An ID is the effect's slot in
// field_effect.c's table, named after the file whose load and free functions fill it
enum {
    FIELD_EFFECT_SHADOW,
    FIELD_EFFECT_DUST,
    FIELD_EFFECT_GRASS,
    FIELD_EFFECT_SURF_POKEMON,
    FIELD_EFFECT_EMOTION_BUBBLE,
    FIELD_EFFECT_FOOTMARK,
    FIELD_EFFECT_REFLECT,
    FIELD_EFFECT_RIPPLE,
    FIELD_EFFECT_SURF_POKEMON_SPLASH,
    FIELD_EFFECT_ROCK_SMASH,
    FIELD_EFFECT_D06_ELECTRIC,
    FIELD_EFFECT_CUT,
    FIELD_EFFECT_FISHING,
    FIELD_EFFECT_BTRAIN,
    FIELD_EFFECT_HIDE,
    FIELD_EFFECT_BUBBLE,
    FIELD_EFFECT_SPLASH,
    FIELD_EFFECT_LEAVES,
    FIELD_EFFECT_FUNFEST_SPARKLE,
    // fldeff_encount.c's phenomena, in the order of fieldmap.h's ENCOUNT_EFFECT_* that play them
    FIELD_EFFECT_ENCOUNTER_GRASS,
    FIELD_EFFECT_ENCOUNTER_REALLY_TALL_GRASS,
    FIELD_EFFECT_ENCOUNTER_DUST_CLOUD,
    FIELD_EFFECT_ENCOUNTER_WATER_0,
    FIELD_EFFECT_ENCOUNTER_WATER_1,
    FIELD_EFFECT_ENCOUNTER_FLYING_SHADOW,
    FIELD_EFFECT_MAX,
    // The ID of an empty slot, and of the empty last entry of the effects' table
    FIELD_EFFECT_NONE = FIELD_EFFECT_MAX,
};

typedef struct FieldEffectTaskStore FieldEffectTaskStore;

typedef void (*FieldEffectTaskFunction)(FieldEffectTask *task, void *work);

// What a task does when it starts, ends, updates and draws
typedef struct {
    // The size of the task's work
    u32 workSize;
    FieldEffectTaskFunction init;
    FieldEffectTaskFunction delete;
    FieldEffectTaskFunction update;
    FieldEffectTaskFunction draw;
} FieldEffectTaskVTable;

struct FieldEffectTask {
    BOOL active;
    u32 mode;
    void *params;
    VecFx32 pos;
    u8 work[0xa0];
    FieldEffectTaskVTable vtable;
    FieldEffectTaskStore *store;
    TCB *tcb;
};

FieldEffects *FieldEffects_Create(Field *field, int count, HeapID heapId);
void FieldEffects_Free(FieldEffects *effects);
void FieldEffects_Update(FieldEffects *effects);
void FieldEffects_Draw(FieldEffects *effects);
Field *FieldEffects_GetField(FieldEffects *effects);
// The field effects' 3D object system, archive, season and whether the area is outdoors
struct FieldG3DObjSystem *FieldEffects_GetFieldMapData(FieldEffects *effects);
ArcTool *FieldEffects_GetArc(FieldEffects *effects);
u32 FieldEffects_GetSeason(FieldEffects *effects);
BOOL FieldEffects_GetAreaIsExterior(FieldEffects *effects);
// Load count effects by ID, free one, and whether one is loaded and its data
void FieldEffects_Load(FieldEffects *effects, const u32 *ids, u32 count);
void FieldEffects_FreeEffect(FieldEffects *effects, u32 id);
BOOL FieldEffects_IsLoaded(FieldEffects *effects, u32 id);
void *FieldEffects_GetHandleData(FieldEffects *effects, u32 id);
void FieldEffects_TCBManagerInit(FieldEffects *effects, u32 count);
// Start a task, at pos if it isn't NULL
FieldEffectTask *FieldEffects_TCBCreate(FieldEffects *effects, const FieldEffectTaskVTable *vtable, const VecFx32 *pos,
                                        u32 mode, void *params, u32 priority);
// End a task, update it, and its parameters, position and work
void FieldEffects_DeleteObject(FieldEffectTask *task);
void FieldEffects_UpdateObject(FieldEffectTask *task);
u32 FieldEffects_GetObjectMode(FieldEffectTask *task);
void *FieldEffects_GetObjectParam(FieldEffectTask *task);
void FieldEffects_GetObjectPosition(FieldEffectTask *task, VecFx32 *pos);
void FieldEffects_SetObjectPosition(FieldEffectTask *task, const VecFx32 *pos);
void *FieldEffects_GetObjectWork(FieldEffectTask *task);
void FieldEffects_SetLuminanceTable(FieldEffects *effects, const u8 *table);
void FieldEffects_ApplyLuminanceTable(FieldEffects *effects, G3DResource *resource);

// fldeff_surf_pokemon.c: the Pokémon an actor surfs on, facing dir at pos, and how it follows the actor, which can
// change; and whether its wake shows
enum {
    // It stays where it is
    SURF_POKEMON_FOLLOW_NONE,
    // It bobs under the actor, which it lifts by its draw offset
    SURF_POKEMON_FOLLOW_BOB,
    // It follows the actor and leaves the actor's draw offset alone, without its wake
    SURF_POKEMON_FOLLOW_KEEP_OFFSET,
};
FieldEffectTask *FieldEffectSurfPokemon_Start(FieldEffects *effects, u16 dir, const VecFx32 *pos, FieldActor *actor,
                                              u32 mode);
void FieldEffectSurfPokemon_SetFollowMode(FieldEffectTask *task, u8 mode);
void FieldEffectSurfPokemon_SetWakeEnabled(FieldEffectTask *task, BOOL showWake);
// A splash of a kind that follows the surfed Pokémon's task, or one at pos that ends with its animation, and
// whether a splash's animation has ended
FieldEffectTask *FieldEffectSurfPokemonSplash_StartOnEffect(FieldEffects *effects, u32 kind, FieldEffectTask *parent);
FieldEffectTask *FieldEffectSurfPokemonSplash_StartAtPosition(FieldEffects *effects, u32 kind, const VecFx32 *pos);
BOOL FieldEffectSurfPokemonSplash_IsFinished(FieldEffectTask *task);
// The effects that every map loads, and their count
extern const u32 STATIC_LOADED_FIELD_EFFECT_IDS[21];
extern const u32 STATIC_LOADED_FIELD_EFFECT_COUNT;

// Each effect's load and free functions, in their own files
void *FieldEffect_Shadow_Create(FieldEffects *effects, HeapID heapId);
void FieldEffect_Shadow_Free(FieldEffects *effects, void *data);
void *playSmokeEffect(FieldEffects *effects, HeapID heapId);
void freeSmokeEffect(FieldEffects *effects, void *data);
void *loadGrassEffects(FieldEffects *effects, HeapID heapId);
void freeGrassEffects(FieldEffects *effects, void *data);
void *FieldEffectSurfPokemon_Create(FieldEffects *effects, HeapID heapId);
void FieldEffectSurfPokemon_Delete(FieldEffects *effects, void *data);
void *FieldEffectEmotionBubble_Create(FieldEffects *effects, HeapID heapId);
void FieldEffectEmotionBubble_Delete(FieldEffects *effects, void *data);
void *Footmark_Init(FieldEffects *effects, HeapID heapId);
void Footmark_Delete(FieldEffects *effects, void *data);
void *FieldEffectReflect_Create(FieldEffects *effects, HeapID heapId);
void FieldEffectReflect_Delete(FieldEffects *effects, void *data);
void *FieldEffectRipple_Create(FieldEffects *effects, HeapID heapId);
void FieldEffectRipple_Delete(FieldEffects *effects, void *data);
void *FieldEffectSurfPokemonSplash_Create(FieldEffects *effects, HeapID heapId);
void FieldEffectSurfPokemonSplash_Delete(FieldEffects *effects, void *data);
void *FieldEffectRockSmash_Create(FieldEffects *effects, HeapID heapId);
void FieldEffectRockSmash_Delete(FieldEffects *effects, void *data);
void *StoneTask_Create(FieldEffects *effects, HeapID heapId);
void D06Electric_Delete(FieldEffects *effects, void *data);
void *FieldEffectCut_Create(FieldEffects *effects, HeapID heapId);
void FieldEffectCut_Delete(FieldEffects *effects, void *data);
void *FieldEffectFishing_Create(FieldEffects *effects, HeapID heapId);
void FieldEffectFishing_Delete(FieldEffects *effects, void *data);
void *FieldEffect_BTrain_Create(FieldEffects *effects, HeapID heapId);
void FieldEffect_BTrain_Free(FieldEffects *effects, void *data);
void *Hide_CreateResources(FieldEffects *effects, HeapID heapId);
void Hide_DeleteResources(FieldEffects *effects, void *data);
// fldeff_hide.c: the object an actor hides in, of a kind (0 to 2); the start of its animation and sound; and whether
// its animation has ended, which it has for a NULL task
FieldEffectTask *HideTask_Start(FieldEffects *effects, FieldActor *actor, u32 kind);
void HideTask_RequestEnd(FieldEffectTask *task);
u16 HideTask_IsFinished(FieldEffectTask *task);
// The bubbles that rise from an actor in the water
void FieldEffectBubble_Start(FieldActor *actor, FieldEffects *effects);
void *FieldEffectBubble_CreateResource(FieldEffects *effects, HeapID heapId);
void FieldEffectBubble_DeleteResource(FieldEffects *effects, void *data);
void *FieldEffectSplash_CreateModelResource(FieldEffects *effects, HeapID heapId);
void FieldEffectSplash_DeleteModelResource(FieldEffects *effects, void *data);
void *FieldEffectLeaves_Create(FieldEffects *effects, HeapID heapId);
void FieldEffectLeaves_Delete(FieldEffects *effects, void *data);
void *FieldEffectFunfestSparkle_Create(FieldEffects *effects, HeapID heapId);
void FieldEffectFunfestSparkle_Delete(FieldEffects *effects, void *data);
void *EncounterTask_CreateGrass(FieldEffects *effects, HeapID heapId);
void *EncounterTask_CreateReallyTallGrass(FieldEffects *effects, HeapID heapId);
void *EncounterTask_CreateDustCloud(FieldEffects *effects, HeapID heapId);
void *EncounterTask_CreateWater0(FieldEffects *effects, HeapID heapId);
void *EncounterTask_CreateWater1(FieldEffects *effects, HeapID heapId);
void *EncounterTask_CreateFlyingShadow(FieldEffects *effects, HeapID heapId);
void EncounterTask_Delete(FieldEffects *effects, void *data);

#endif // POKEBW2_FIELD_EFFECT_EFFECT_H
