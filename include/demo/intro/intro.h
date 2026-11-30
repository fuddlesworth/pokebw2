#ifndef POKEBW2_DEMO_INTRO_INTRO_H
#define POKEBW2_DEMO_INTRO_INTRO_H

#include "types.h"
#include "demo/title/title_background_save.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "pml/pml_multi_cell_sprite.h"
#include "struct_decls.h"
#include "system/game/game_config.h"

// The intro of a new game, overlay 294, which ov162 runs before and after the name entry
#define OVERLAY_INTRO OVERLAY_ID(294)

// Which part of the intro runs, as the number of the script it starts from: ov162 runs the intro, then the player's
// name entry, the intro again, the rival's name entry, and the intro once more
// The missing numbers are steps of the intro's script, which only its own jumps reach
enum {
    INTRO_MODE_START = 1,
    INTRO_MODE_PLAYER_NAMED = 7,
    INTRO_MODE_RIVAL_NAMED = 10,
};

// What ov162 does once the intro ends: runs the name entry that the intro asked for, the rival's name entry, or starts
// the game
enum {
    INTRO_RESULT_DONE,
    INTRO_RESULT_ENTER_NAME,
    INTRO_RESULT_ENTER_RIVAL_NAME,
};

typedef struct {
    PlayerInfo *playerInfo;
    Config *config;
    // INTRO_MODE_*
    u32 mode;
    // ov162's creation of the save data, which runs while the intro does
    SaveControlInterrupt *saveTask;
    // The handle of the Pokémon's cry
    u32 pokemonVoice;
    const u16 *rivalName;
    // INTRO_RESULT_*
    u32 result;
} IntroParam;

typedef struct IntroGraphic IntroGraphic;
typedef struct IntroCommand IntroCommand;
typedef struct IntroMultiCellSprite IntroMultiCellSprite;
typedef struct IntroG3d IntroG3d;
typedef struct IntroParticle IntroParticle;
typedef struct IntroMessage IntroMessage;

extern const GameProcFunctions INTRO_PROC_FUNCTIONS;
// The sound sequences that the intro plays, which ov162 loads before it
extern const u32 INTRO_SOUND_COUNT;
extern const u32 INTRO_SOUNDS[];

// intro_graphic.c
IntroGraphic *IntroGraphic_Create(u32 layout, u32 mode, HeapID heapId);
void IntroGraphic_Free(IntroGraphic *graphic);
void IntroGraphic_Update(IntroGraphic *graphic);
void IntroGraphic_Begin3D(IntroGraphic *graphic);
void IntroGraphic_End3D(IntroGraphic *graphic);
CellActorUnit *IntroGraphic_GetCellActorUnit(IntroGraphic *graphic);

// intro_cmd.c
IntroCommand *IntroCommand_Create(IntroG3d *g3d, IntroParticle *particle, IntroMultiCellSprite *multiCellSprite,
                                  IntroParam *param, IntroGraphic *graphic, HeapID heapId);
void IntroCommand_Free(IntroCommand *cmd);
// Runs the script, and returns FALSE once it has ended
BOOL IntroCommand_Update(IntroCommand *cmd);

// intro_msg.c
typedef struct {
    u32 message;
    s32 value;
} IntroMenuItem;

// IntroMessage_GetMenuResult's results
enum {
    INTRO_MENU_NONE,
    INTRO_MENU_CHOSEN,
    INTRO_MENU_CANCELLED,
};

IntroMessage *IntroMessage_Create(HeapID heapId);
void IntroMessage_Free(IntroMessage *msg);
void IntroMessage_LoadMessages(IntroMessage *msg, BOOL preload, u16 fileId);
void IntroMessage_Update(IntroMessage *msg);
void IntroMessage_Print(IntroMessage *msg, u32 messageId, BOOL frame);
void IntroMessage_Clear(IntroMessage *msg);
u32 IntroMessage_GetPrintState(IntroMessage *msg);
BOOL IntroMessage_UpdatePrint(IntroMessage *msg);
void IntroMessage_OpenMenu(IntroMessage *msg, const IntroMenuItem *items, u32 count, BOOL cancelable);
void IntroMessage_CloseMenu(IntroMessage *msg);
void IntroMessage_UpdateMenu(IntroMessage *msg);
u32 IntroMessage_GetMenuResult(IntroMessage *msg, s32 *value);
WordSet *IntroMessage_GetWordSet(IntroMessage *msg);
void IntroMessage_ShowWaitIcon(IntroMessage *msg);
void IntroMessage_HideWaitIcon(IntroMessage *msg);

// intro_mcss.c
IntroMultiCellSprite *IntroMultiCellSprite_Create(HeapID heapId, u32 mode);
void IntroMultiCellSprite_Free(IntroMultiCellSprite *multiCellSprite);
void IntroMultiCellSprite_Draw(IntroMultiCellSprite *multiCellSprite);
void IntroMultiCellSprite_Add(IntroMultiCellSprite *multiCellSprite, fx32 x, fx32 y, fx32 z,
                              const MultiCellSpriteLoadInfo *info, u8 index);
void IntroMultiCellSprite_AddPokemon(IntroMultiCellSprite *multiCellSprite, fx32 x, fx32 y, fx32 z, u32 species,
                                     u8 index);
void IntroMultiCellSprite_SetVisible(IntroMultiCellSprite *multiCellSprite, BOOL visible, u8 index);
void IntroMultiCellSprite_SetAnimation(IntroMultiCellSprite *multiCellSprite, u8 index, u32 animation,
                                       BOOL restartAtEnd);
BOOL IntroMultiCellSprite_IsAnimationEnded(IntroMultiCellSprite *multiCellSprite, u8 index);
void IntroMultiCellSprite_ClearAnimationEnded(IntroMultiCellSprite *multiCellSprite, u8 index);
void IntroMultiCellSprite_SetAlpha(IntroMultiCellSprite *multiCellSprite, u8 index, u32 alpha);
void IntroMultiCellSprite_SetFlipV(IntroMultiCellSprite *multiCellSprite, u8 index, BOOL enable);
BOOL IntroMultiCellSprite_MoveX(IntroMultiCellSprite *multiCellSprite, u8 index, fx32 step, fx32 target);
BOOL IntroMultiCellSprite_DecreaseY(IntroMultiCellSprite *multiCellSprite, fx32 step, fx32 min);
void IntroMultiCellSprite_Update(IntroMultiCellSprite *multiCellSprite);

// intro_g3d.c
// The gender model's animation modes. Stored INITIAL is idle; SetMode(INITIAL)
// starts from frame 60 and changes the stored mode to PREVIEW_MALE.
enum {
    INTRO_G3D_MODE_INITIAL = 0,
    INTRO_G3D_MODE_PREVIEW_MALE,
    INTRO_G3D_MODE_PREVIEW_FEMALE,
    INTRO_G3D_MODE_CONFIRM_MALE,
    INTRO_G3D_MODE_CONFIRM_FEMALE,
};

IntroG3d *IntroG3d_Create(IntroGraphic *graphic, u32 mode, HeapID heapId);
void IntroG3d_Free(IntroG3d *g3d);
void IntroG3d_Draw(IntroG3d *g3d);
BOOL IntroG3d_Open(IntroG3d *g3d);
void IntroG3d_SetVisible(IntroG3d *g3d, BOOL visible);
void IntroG3d_SetMode(IntroG3d *g3d, u32 mode);
BOOL IntroG3d_Animate(IntroG3d *g3d);
BOOL IntroG3d_AnimateBack(IntroG3d *g3d);
void IntroG3d_SetFrame(IntroG3d *g3d, u32 frame);

// intro_particle.c
IntroParticle *IntroParticle_Create(IntroGraphic *graphic, HeapID heapId);
void IntroParticle_Free(IntroParticle *particle);
void IntroParticle_Update(IntroParticle *particle);
void IntroParticle_SetPosition(IntroParticle *particle, fx32 x, fx32 y, fx32 z);

#endif // POKEBW2_DEMO_INTRO_H
