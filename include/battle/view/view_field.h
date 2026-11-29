#ifndef POKEBW2_BATTLE_VIEW_VIEW_FIELD_H
#define POKEBW2_BATTLE_VIEW_VIEW_FIELD_H

// Overlay 168's btlv_field.c (named by its string), the battle view's field: the ground and weather model around the
// stage. BattleViewField_Create is swan's name; the other names are ours

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// studioMode is BTL_STUDIO_MODE_*, which picks Pokéstar Studios' fields; fieldParam, from the studio's rules, is a
// playback's field, the field in the low byte and its variant in the high one
BattleViewField *BattleViewField_Create(BOOL unused, u8 fieldId, u8 variant, HeapID heapId, u32 studioMode,
                                        s32 fieldParam, BOOL alternateFieldVariant);
void BattleViewField_Reload(BattleViewField *field, s32 fieldParam);
void BattleViewField_Delete(BattleViewField *field);
void BattleViewField_Main(BattleViewField *field);
void BattleViewField_Draw(BattleViewField *field);
void BattleViewField_StartPaletteFade(BattleViewField *field, u8 evy, u8 targetEvy, u8 waitFrames, u16 color);
BOOL BattleViewField_IsPaletteFading(BattleViewField *field);
void BattleViewField_SetHidden(BattleViewField *field, BOOL hide);

#endif // POKEBW2_BATTLE_VIEW_VIEW_FIELD_H
