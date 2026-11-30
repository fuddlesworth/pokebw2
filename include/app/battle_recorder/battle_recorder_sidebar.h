#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_SIDEBAR_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_SIDEBAR_H

#include "types.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Battle Recorder's sidebars (br_sidebar.c), the strips along the edges of the screens that move between its
// screens

BattleRecorderSidebar *BattleRecorderSidebar_Init(CellActorUnit *unit, BattleRecorderFade *fade,
                                                  BattleRecorderResource *res, HeapID heapId);
void BattleRecorderSidebar_Exit(BattleRecorderSidebar *work, BattleRecorderResource *res);
void BattleRecorderSidebar_Main(BattleRecorderSidebar *work);
// Slide the sidebars in and sway them, or slide them back out
void BattleRecorderSidebar_StartOpen(BattleRecorderSidebar *work);
void BattleRecorderSidebar_StartBound(BattleRecorderSidebar *work);
void BattleRecorderSidebar_StartClose(BattleRecorderSidebar *work);
// Puts the sidebars where the slide in ends
void BattleRecorderSidebar_SetEndPosition(BattleRecorderSidebar *work);
// Shows or hides the sidebars of a screen (CELL_ACTOR_SURFACE_MAIN or CELL_ACTOR_SURFACE_SUB)
void BattleRecorderSidebar_SetVisible(BattleRecorderSidebar *work, u32 display, BOOL isVisible);

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_SIDEBAR_H
