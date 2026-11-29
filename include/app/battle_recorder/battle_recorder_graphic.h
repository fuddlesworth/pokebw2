#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_GRAPHIC_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_GRAPHIC_H

#include "types.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Battle Recorder's graphics system (br_graphic.c): the BG system, the cell actors and the VBlank task

// The VRAM setup: the Battle Recorder's, or the musical photos', which draw in 3D
enum {
    BATTLE_RECORDER_GRAPHIC_TYPE_NORMAL,
    BATTLE_RECORDER_GRAPHIC_TYPE_MUSICAL,
};

// The display mode with BG0 in 3D, which nothing reads
extern const BGSystemLCDConfig BATTLE_RECORDER_GRAPHIC_LCD_CONFIG_3D;

BattleRecorderGraphic *BattleRecorderGraphic_Init(u32 type, u32 displayLayout, HeapID heapId);
void BattleRecorderGraphic_Exit(BattleRecorderGraphic *p_work);
void BattleRecorderGraphic_Main(BattleRecorderGraphic *p_work);
CellActorUnit *BattleRecorderGraphic_GetClunit(const BattleRecorderGraphic *p_work);
// Releases the main screen's BGs to draw BG0 in 3D, and sets them up again
void BattleRecorderGraphic_StartMain3D(BattleRecorderGraphic *p_work, HeapID heapId);
void BattleRecorderGraphic_EndMain3D(BattleRecorderGraphic *p_work, HeapID heapId);

// Reconstructed, not known from the ROM. MWCC puts BATTLE_RECORDER_GRAPHIC_LCD_CONFIG_3D in the section of
// br_graphic.c's other data, as the ROM has it, only when some code reads it before its definition. Nothing calls this
static inline void BattleRecorderGraphic_SetLCDConfig3D(void) {
    GFL_BGSystemSetLCDConfig(&BATTLE_RECORDER_GRAPHIC_LCD_CONFIG_3D);
}

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_GRAPHIC_H
