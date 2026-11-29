#ifndef POKEBW2_BATTLE_VIEW_VIEW_GAUGE_H
#define POKEBW2_BATTLE_VIEW_VIEW_GAUGE_H

// Overlay 168's btlv_gauge.c (named by its string), the battle view's gauges: each battler's name box with its level,
// HP bar and numbers, EXP bar, status icon and caught mark, and the pinch music. The names are ours; swan has none for
// this file

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The battle view's positions, which index the gauges: 0 and 1 in single battles, 2 to 5 in double battles and 2 to 7
// in triple and rotation battles, the player's even. An enum, which MWCC doesn't propagate constants into, so some
// loops over the gauges test their bound before the first pass
typedef enum {
    BATTLE_VIEW_GAUGE_POSITION_MAX = 8,
} BattleViewGaugePosition;

// The status icon's sequences, which BattleViewGauge_SetStatus picks by condition (CONDITION_*) and
// BattleViewGauge_GetStatus returns; sequence 7 is condition 6's
#define BATTLE_VIEW_GAUGE_STATUS_PARALYSIS 1
#define BATTLE_VIEW_GAUGE_STATUS_FREEZE 2
#define BATTLE_VIEW_GAUGE_STATUS_SLEEP 3
#define BATTLE_VIEW_GAUGE_STATUS_POISON 4
#define BATTLE_VIEW_GAUGE_STATUS_BURN 5
#define BATTLE_VIEW_GAUGE_STATUS_NONE 8

// studioMode is BTL_STUDIO_MODE_*: a movie's playback shows no gauges and only keeps the statuses
BattleViewGauge *BattleViewGauge_Create(Font *font, u32 studioMode, HeapID heapId);
void BattleViewGauge_Delete(BattleViewGauge *gauge);
void BattleViewGauge_Update(BattleViewGauge *gauge);
// type is the battle's style, BTL_STYLE_*; index the gauge, by view position, even for the player's side
void BattleViewGauge_SetBattleMon(BattleViewGauge *gauge, BattleMainModule *mainModule, BattleMon *mon, u32 type,
                                  int index);
void BattleViewGauge_SetPartyPkm(BattleViewGauge *gauge, PokemonDexSave *pokedex, PartyPkm *pkm, u32 type, int index);
u32 BattleViewGauge_PaletteFile(void);
void BattleViewGauge_Hide(BattleViewGauge *gauge, int index);
void BattleViewGauge_SetPosition(BattleViewGauge *gauge, int index, const CellActorPosition *offset);
void BattleViewGauge_StartHpChange(BattleViewGauge *gauge, int index, s32 hp);
void BattleViewGauge_SetHpAtOnce(BattleViewGauge *gauge, int index, s32 hp);
void BattleViewGauge_StartExpGain(BattleViewGauge *gauge, int index, s32 exp);
void BattleViewGauge_StartLevelUp(BattleViewGauge *gauge, BattleMon *mon, int index);
BOOL BattleViewGauge_IsBusy(BattleViewGauge *gauge);
// side 2 is both sides
void BattleViewGauge_SetSideVisible(BattleViewGauge *gauge, BOOL visible, u32 side);
void BattleViewGauge_SetVisible(BattleViewGauge *gauge, BOOL visible, int index);
BOOL BattleViewGauge_IsShown(BattleViewGauge *gauge, int index);
BOOL BattleViewGauge_CheckChanged(BattleViewGauge *gauge, int index);
void BattleViewGauge_SetStatus(BattleViewGauge *gauge, u32 status, int index);
// index 8 stops every gauge's shake without starting one
void BattleViewGauge_StartShake(BattleViewGauge *gauge, int index);
BOOL BattleViewGauge_IsPinch(BattleViewGauge *gauge);
void BattleViewGauge_SetPinch(BattleViewGauge *gauge, BOOL pinch);
void BattleViewGauge_SetBgm(BattleViewGauge *gauge, u32 bgm);
void BattleViewGauge_SetBgmReplayed(BattleViewGauge *gauge, BOOL replayed);
void BattleViewGauge_SetNoPinchBgm(BattleViewGauge *gauge, BOOL noPinchBgm);
BOOL BattleViewGauge_GetStatus(BattleViewGauge *gauge, int index, u32 *color, u32 *status);
void BattleViewGauge_RequestNumberToggle(BattleViewGauge *gauge);
void BattleViewGauge_HideStatus(BattleViewGauge *gauge, int index);

// The separate icon used for badly poisoned Pokemon (condition code6).
#define BATTLE_VIEW_GAUGE_STATUS_BAD_POISON 7

// SetSideVisible applies to both sides for this value.
#define BATTLE_VIEW_GAUGE_SIDE_BOTH 2

// StartShake stops the previous gauge shake without selecting a new gauge.
#define BATTLE_VIEW_GAUGE_SHAKE_STOP 8

#endif // POKEBW2_BATTLE_VIEW_VIEW_GAUGE_H
