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

// The status icon's sequences, which BtlvGauge_SetStatus picks by condition (CONDITION_*) and BtlvGauge_GetStatus
// returns; sequence 7 is condition 6's
#define BATTLE_VIEW_GAUGE_STATUS_PARALYSIS 1
#define BATTLE_VIEW_GAUGE_STATUS_FREEZE 2
#define BATTLE_VIEW_GAUGE_STATUS_SLEEP 3
#define BATTLE_VIEW_GAUGE_STATUS_POISON 4
#define BATTLE_VIEW_GAUGE_STATUS_BURN 5
#define BATTLE_VIEW_GAUGE_STATUS_NONE 8

// studioMode is BTL_STUDIO_MODE_*: a movie's playback shows no gauges and only keeps the statuses
BtlvGauge *BtlvGauge_Create(Font *font, u32 studioMode, HeapID heapId);
void BtlvGauge_Delete(BtlvGauge *gauge);
void BtlvGauge_Update(BtlvGauge *gauge);
// type is the battle's style, BTL_STYLE_*; index the gauge, by view position, even for the player's side
void BtlvGauge_SetBattleMon(BtlvGauge *gauge, BtlMainModule *mainModule, BattleMon *mon, u32 type, int index);
void BtlvGauge_SetPartyPkm(BtlvGauge *gauge, PokeDexSave *pokedex, PartyPkm *pkm, u32 type, int index);
u32 BattleViewGauge_PaletteFile(void);
void BtlvGauge_Hide(BtlvGauge *gauge, int index);
void BtlvGauge_SetPos(BtlvGauge *gauge, int index, const ClActorPos *offset);
void BtlvGauge_StartHpChange(BtlvGauge *gauge, int index, s32 hp);
void BtlvGauge_SetHpAtOnce(BtlvGauge *gauge, int index, s32 hp);
void BtlvGauge_StartExpGain(BtlvGauge *gauge, int index, s32 exp);
void BtlvGauge_StartLevelUp(BtlvGauge *gauge, BattleMon *mon, int index);
BOOL BtlvGauge_IsBusy(BtlvGauge *gauge);
// side 2 is both sides
void BtlvGauge_SetSideVisible(BtlvGauge *gauge, BOOL visible, u32 side);
void BtlvGauge_SetVisible(BtlvGauge *gauge, BOOL visible, int index);
BOOL BtlvGauge_IsShown(BtlvGauge *gauge, int index);
BOOL BattleViewGauge_CheckChanged(BtlvGauge *gauge, int index);
void BtlvGauge_SetStatus(BtlvGauge *gauge, u32 status, int index);
// index 8 stops every gauge's shake without starting one
void BtlvGauge_StartShake(BtlvGauge *gauge, int index);
BOOL BtlvGauge_IsPinch(BtlvGauge *gauge);
void BtlvGauge_SetPinch(BtlvGauge *gauge, BOOL pinch);
void BtlvGauge_SetBgm(BtlvGauge *gauge, u32 bgm);
void BtlvGauge_SetBgmReplayed(BtlvGauge *gauge, BOOL replayed);
void BtlvGauge_SetNoPinchBgm(BtlvGauge *gauge, BOOL noPinchBgm);
BOOL BtlvGauge_GetStatus(BtlvGauge *gauge, int index, u32 *color, u32 *status);
void BtlvGauge_RequestNumberToggle(BtlvGauge *gauge);
void BattleViewGauge_HideStatus(BtlvGauge *gauge, int index);

// The separate icon used for badly poisoned Pokemon (condition code6).
#define BATTLE_VIEW_GAUGE_STATUS_BAD_POISON 7

// SetSideVisible applies to both sides for this value.
#define BTLV_GAUGE_SIDE_BOTH 2

// StartShake stops the previous gauge shake without selecting a new gauge.
#define BATTLE_VIEW_GAUGE_SHAKE_STOP 8

#endif // POKEBW2_BATTLE_VIEW_VIEW_GAUGE_H
