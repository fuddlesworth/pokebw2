#ifndef POKEBW2_BATTLE_VIEW_VIEW_MULTI_CELL_SPRITE_H
#define POKEBW2_BATTLE_VIEW_VIEW_MULTI_CELL_SPRITE_H

// Overlay 168's btlv_mcss.c (named by its string), the battle view's Pokémon sprites: it wraps the MULTI_CELL_SPRITE
// sprite system, loading, placing, scaling, animating and recoloring each battler's sprite, and moves them with tasks.
// The names are ours; swan has none for this file

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "pml/pml_multi_cell_sprite.h"
#include "struct_decls.h"

// A sprite's position: 0 and 1 the Pokémon of a single battle, 2 to 7 those of the other battles, even on the player's
// side, and from 8 on the trainers. An enum, so MWCC keeps the first test of the loops over the positions
typedef enum {
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_FIRST = 0,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_PLAYER = 0, // the player's Pokémon of a single battle
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_SINGLE_ENEMY = 1,  // the opponent's
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER = 8,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_MAX = 14,
    // No position, as an effect's attacker or defender
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_NONE = 0xff,
} BattleViewMultiCellSpritePosition;

// What BattleViewMultiCellSprite_GetFlags returns of a sprite
#define BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_SUBSTITUTE_ACTIVE                                                           \
    (1 << 0) // substitute remains active even while its doll sprite is hidden
#define BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_RARE (1 << 1)       // shiny
#define BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_SUBSTITUTE (1 << 2) // the sprite shows the substitute
#define BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_N_POKEMON (1 << 3)  // one of N's Pokémon
#define BATTLE_VIEW_MULTI_CELL_SPRITE_FLAG_FAMOUS (1 << 4)     // a Pokéstar fame of 4 or more

// A move of a sprite around a circle, which BattleViewMultiCellSprite_MoveCircle copies from pos on into its task. The
// alignment of work, here and in BattleViewMultiCellSpriteShake, is a guess: it changes no layout, only how MWCC
// compiles accesses through the member, and with it the end callbacks load work before pos, as the original does
// (docs/matching.md, Loops: "Where a member's alignment is written")
typedef struct {
    ATTRIBUTE_ALIGN(4) BattleViewMultiCellSprite *work; // 0x00
    s32 pos;                                            // 0x04
    s32 mode;         // 0x08  bit 0: the other way round; bits 1-2: the plane, 0: y-z, 1: x-z, 2: x-y
    u32 start;        // 0x0c  the circle point it starts from, 0-3; mirrored for the enemy side
    fx32 radius1;     // 0x10
    fx32 radius2;     // 0x14
    s32 frames;       // 0x18  steps by turn
    s32 wait;         // 0x1c  frames between steps
    s32 count;        // 0x20  turns
    s32 turnWait;     // 0x24  frames to wait after each turn
    s32 angle;        // 0x28
    s32 speed;        // 0x2c
    s32 waitCount;    // 0x30
    s32 turnWaitLeft; // 0x34
    u32 seq;          // 0x38  the position's move counter when the task started
} BattleViewMultiCellSpriteCircle;

// A shake of a sprite along an axis by a sine, which BattleViewMultiCellSprite_Shake copies into its task
typedef struct {
    ATTRIBUTE_ALIGN(4) BattleViewMultiCellSprite *work; // 0x00
    s32 pos;                                            // 0x04
    VecFx32 start;                                      // 0x08  the position, read when the shake starts
    s32 axis;                                           // 0x14  0: x, otherwise y
    fx32 angle;                                         // 0x18  the sine's angle, a 16-bit angle in fx32
    fx32 speed;                                         // 0x1c
    fx32 amplitude;                                     // 0x20
    s32 frames;                                         // 0x24
    u32 seq;                                            // 0x28  the position's move counter when the task started
} BattleViewMultiCellSpriteShake;

BattleViewMultiCellSprite *BattleViewMultiCellSprite_Create(u32 battleStyle, TCBManager *tcbManager, HeapID heapId);
void BattleViewMultiCellSprite_Delete(BattleViewMultiCellSprite *work);
void BattleViewMultiCellSprite_Main(BattleViewMultiCellSprite *work);
void BattleViewMultiCellSprite_Draw(BattleViewMultiCellSprite *work);
void BattleViewMultiCellSprite_AddPokemon(BattleViewMultiCellSprite *work, PartyPkm *pkm, int pos);
void BattleViewMultiCellSprite_AddTrainer(BattleViewMultiCellSprite *work, u32 trainerType, int pos);
void BattleViewMultiCellSprite_Remove(BattleViewMultiCellSprite *work, int pos);
void BattleViewMultiCellSprite_SetSideScale(BattleViewMultiCellSprite *work, fx32 scaleNear, fx32 scaleFar);
void BattleViewMultiCellSprite_SetPosition(BattleViewMultiCellSprite *work, int pos, fx32 x, fx32 y, fx32 z);
void BattleViewMultiCellSprite_SetFlatAll(BattleViewMultiCellSprite *work);
void BattleViewMultiCellSprite_ClearFlatAll(BattleViewMultiCellSprite *work);
void BattleViewMultiCellSprite_SetFlat(BattleViewMultiCellSprite *work, int pos);
void BattleViewMultiCellSprite_ClearFlat(BattleViewMultiCellSprite *work, int pos);
void BattleViewMultiCellSprite_SetAnimPause(BattleViewMultiCellSprite *work, int pos, int mode);
BOOL BattleViewMultiCellSprite_GetVanish(BattleViewMultiCellSprite *work, int pos);
void BattleViewMultiCellSprite_SetVanish(BattleViewMultiCellSprite *work, int pos, int mode);
void BattleViewMultiCellSprite_GetDefaultPosition(BattleViewMultiCellSprite *work, VecFx32 *out, int pos);
void BattleViewMultiCellSprite_GetDefaultPositionForStyle(BattleViewMultiCellSprite *work, VecFx32 *out, int pos,
                                                          u32 battleStyle);
fx32 BattleViewMultiCellSprite_GetDefaultScale(BattleViewMultiCellSprite *work, int pos, BOOL flat);
void BattleViewMultiCellSprite_SetShadows(BattleViewMultiCellSprite *work, BOOL shadows);
void BattleViewMultiCellSprite_SetShadowVanish(BattleViewMultiCellSprite *work, int pos, u8 value);
void BattleViewMultiCellSprite_SetAnimSpeed(BattleViewMultiCellSprite *work, int pos, fx32 speed);
void BattleViewMultiCellSprite_MovePosition(BattleViewMultiCellSprite *work, int pos, int type, VecFx32 *dest,
                                            s32 frames, s32 wait, s32 count);
void BattleViewMultiCellSprite_MoveScaleOffset(BattleViewMultiCellSprite *work, int pos, int type, VecFx32 *dest,
                                               s32 frames, s32 wait, s32 count);
void BattleViewMultiCellSprite_MoveScale(BattleViewMultiCellSprite *work, int pos, int type, VecFx32 *dest, s32 frames,
                                         s32 wait, s32 count);
void BattleViewMultiCellSprite_MoveShadowScaleOffset(BattleViewMultiCellSprite *work, int pos, int type, VecFx32 *dest,
                                                     s32 frames, s32 wait, s32 count);
void BattleViewMultiCellSprite_MoveRotation(BattleViewMultiCellSprite *work, int pos, int type, VecFx32 *dest,
                                            s32 frames, s32 wait, s32 count);
void BattleViewMultiCellSprite_SwapPositions(BattleViewMultiCellSprite *work, int position1, int pos2);
void BattleViewMultiCellSprite_Blink(BattleViewMultiCellSprite *work, int pos, int type, s32 wait, s32 count);
void BattleViewMultiCellSprite_MoveAlpha(BattleViewMultiCellSprite *work, int pos, int type, int alpha, s32 frames,
                                         s32 wait, s32 count);
void BattleViewMultiCellSprite_MoveCircle(BattleViewMultiCellSprite *work, BattleViewMultiCellSpriteCircle *param);
void BattleViewMultiCellSprite_Shake(BattleViewMultiCellSprite *work, BattleViewMultiCellSpriteShake *param);
void BattleViewMultiCellSprite_MoveLevel(BattleViewMultiCellSprite *work, int pos, int type, int level, s32 frames,
                                         s32 wait, s32 count);
BOOL BattleViewMultiCellSprite_IsBusy(BattleViewMultiCellSprite *work, int pos);
BOOL BattleViewMultiCellSprite_IsAnyBusy(BattleViewMultiCellSprite *work);
BOOL BattleViewMultiCellSprite_Exists(BattleViewMultiCellSprite *work, int pos);
void BattleViewMultiCellSprite_StartPaletteFade(BattleViewMultiCellSprite *work, int pos, u8 startEvy, u8 endEvy,
                                                u8 wait, u32 color);
void BattleViewMultiCellSprite_ChangePokemon(BattleViewMultiCellSprite *work, int pos, PartyPkm *pkm);
u16 BattleViewMultiCellSprite_GetWeight(BattleViewMultiCellSprite *work, int pos);
u32 BattleViewMultiCellSprite_GetFlags(BattleViewMultiCellSprite *work, int pos);
BOOL BattleViewMultiCellSprite_IsNoBounce(BattleViewMultiCellSprite *work, int pos);
u8 BattleViewMultiCellSprite_GetStopCellFlags(BattleViewMultiCellSprite *work, int pos);
void BattleViewMultiCellSprite_SetSubstitute(BattleViewMultiCellSprite *work, int pos, BOOL substitute,
                                             BOOL updateActiveFlag);
void BattleViewMultiCellSprite_Transform(BattleViewMultiCellSprite *work, int targetPosition, int pos);
void BattleViewMultiCellSprite_ReloadSprite(BattleViewMultiCellSprite *work, int pos,
                                            const MultiCellSpriteLoadInfo *info);
u32 BattleViewMultiCellSprite_PlayCry(BattleViewMultiCellSprite *work, int pos, int speed, int volume, int chorusVolume,
                                      int chorusSpeed, int reverse);
void BattleViewMultiCellSprite_StartRotation(BattleViewMultiCellSprite *work, int side, int dir, BOOL playSe);
u32 BattleViewMultiCellSprite_GetBall(BattleViewMultiCellSprite *work, int pos);
void BattleViewMultiCellSprite_SetupPokemonLoadInfo(BattleViewMultiCellSprite *work, PartyPkm *pkm,
                                                    MultiCellSpriteLoadInfo *info, int pos);
BOOL BattleViewMultiCellSprite_SetAnimation(BattleViewMultiCellSprite *work, int pos, int anim);
void BattleViewMultiCellSprite_WatchAnimationEnd(BattleViewMultiCellSprite *work, int pos);
BOOL BattleViewMultiCellSprite_IsAnimationSet(BattleViewMultiCellSprite *work, int pos);
void BattleViewMultiCellSprite_ResetPosition(BattleViewMultiCellSprite *work, int pos);
// byPosition reverses the cells of the sprites at the positions of a double or triple battle that need it
// (MultiCellSprite_SetReverse), otherwise none
void BattleViewMultiCellSprite_SetReverse(BattleViewMultiCellSprite *work, int pos, BOOL byPosition);
BOOL BattleViewMultiCellSprite_CheckChanged(BattleViewMultiCellSprite *work, int pos);
void BattleViewMultiCellSprite_SaveVanish(BattleViewMultiCellSprite *work);
void BattleViewMultiCellSprite_RestoreVanish(BattleViewMultiCellSprite *work);

// Slots of the non-single position tables and their trainers; numbering follows the table, not screen order.
enum {
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_1 = 2,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_1 = 3,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_2 = 4,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_2 = 5,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_PLAYER_3 = 6,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_ENEMY_3 = 7,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_PLAYER_1 = 8,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_ENEMY_1 = 9,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_PLAYER_2 = 10,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_ENEMY_2 = 11,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_PLAYER_3 = 12,
    BATTLE_VIEW_MULTI_CELL_SPRITE_POSITION_TRAINER_ENEMY_3 = 13,
};

// SetAnimPause resumes, pauses, freezes or unfreezes the sprite animation.
enum {
    BATTLE_VIEW_MULTI_CELL_SPRITE_PAUSE_RESUME = 0,
    BATTLE_VIEW_MULTI_CELL_SPRITE_PAUSE_PAUSE = 1,
    BATTLE_VIEW_MULTI_CELL_SPRITE_PAUSE_FREEZE = 2,
    BATTLE_VIEW_MULTI_CELL_SPRITE_PAUSE_UNFREEZE = 3,
};

// The private flipV-mode helper controls MULTI_CELL_SPRITE's flipV flag and its persistent lock.
enum {
    BATTLE_VIEW_MULTI_CELL_SPRITE_FLIP_V_CLEAR = 0,
    BATTLE_VIEW_MULTI_CELL_SPRITE_FLIP_V_SET = 1,
    BATTLE_VIEW_MULTI_CELL_SPRITE_FLIP_V_TOGGLE = 2,
    BATTLE_VIEW_MULTI_CELL_SPRITE_FLIP_V_LOCK = 3,
    BATTLE_VIEW_MULTI_CELL_SPRITE_FLIP_V_UNLOCK = 4,
};

// SetVanish visibility modes; SAVE_HIDE remembers a previously hidden sprite.
enum {
    BATTLE_VIEW_MULTI_CELL_SPRITE_VANISH_SHOW = 0,
    BATTLE_VIEW_MULTI_CELL_SPRITE_VANISH_HIDE = 1,
    BATTLE_VIEW_MULTI_CELL_SPRITE_VANISH_TOGGLE = 2,
    BATTLE_VIEW_MULTI_CELL_SPRITE_VANISH_SAVE_HIDE = 3,
    BATTLE_VIEW_MULTI_CELL_SPRITE_VANISH_RESTORE = 4,
};

// Blink toggles the flipV flag repeatedly or sets/clears it immediately.
enum {
    BATTLE_VIEW_MULTI_CELL_SPRITE_BLINK_REPEAT = 2,
    BATTLE_VIEW_MULTI_CELL_SPRITE_BLINK_SET = 3,
    BATTLE_VIEW_MULTI_CELL_SPRITE_BLINK_CLEAR = 4,
};

// MovePosition extensions: step to the default position or set it immediately.
enum {
    BATTLE_VIEW_MULTI_CELL_SPRITE_MOVE_RETURN = 5,
    BATTLE_VIEW_MULTI_CELL_SPRITE_MOVE_RESET = 6,
};

// The local ellipse center lies along positive/negative a or b from its initial point; a/b map to the chosen plane.
enum {
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_CENTER_POSITIVE_A = 0,
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_CENTER_NEGATIVE_A = 1,
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_CENTER_POSITIVE_B = 2,
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_CENTER_NEGATIVE_B = 3,
};

// The coordinate pair used after extracting the circle plane from mode bits1-2.
enum {
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_PLANE_ZY = 0,
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_PLANE_XZ = 1,
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_PLANE_XY = 2,
};

// Circle mode combines its coordinate plane with the angle direction in bit0.
enum {
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_ZY_FORWARD = 0,
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_ZY_REVERSE = 1,
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_XZ_FORWARD = 2,
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_XZ_REVERSE = 3,
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_XY_FORWARD = 4,
    BATTLE_VIEW_MULTI_CELL_SPRITE_CIRCLE_XY_REVERSE = 5,
};

// Rotation direction-table indices; these differ from StartRotation selection modes.
enum {
    BATTLE_VIEW_MULTI_CELL_SPRITE_ROTATE_THIRD = 0,
    BATTLE_VIEW_MULTI_CELL_SPRITE_ROTATE_SECOND = 1,
};

#endif // POKEBW2_BATTLE_VIEW_VIEW_MULTI_CELL_SPRITE_H
