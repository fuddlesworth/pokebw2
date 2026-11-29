#ifndef POKEBW2_BATTLE_VIEW_VIEW_CELL_ACTOR_H
#define POKEBW2_BATTLE_VIEW_VIEW_CELL_ACTOR_H

// Overlay 168's btlv_clact.c (named by its string), the battle view's 2D cell actors: the effects' OBJ actors with
// their resources, their moves, scalings and palette fades, and the turn gauge and its popup on the main screen while a
// movie is filmed. The names are ours; swan has none for this file

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// studioMode is BTL_STUDIO_MODE_*
BattleViewCellActor *BattleViewCellActor_Create(TCBManager *tcbManager, HeapID heapId, u32 studioMode);
void BattleViewCellActor_Delete(BattleViewCellActor *work);
void BattleViewCellActor_Draw(BattleViewCellActor *work);
int BattleViewCellActor_AddActor(BattleViewCellActor *work, u32 arcId, u32 fileId, s16 x, s16 y, fx32 scaleX,
                                 fx32 scaleY);
int BattleViewCellActor_AddActorEx(BattleViewCellActor *work, u32 arcId, u32 charFileId, u32 plttFileId, u32 cellFileId,
                                   u32 animFileId, s16 x, s16 y, fx32 scaleX, fx32 scaleY);
void BattleViewCellActor_SetGauge(BattleViewCellActor *work, int count, int pos);
void BattleViewCellActor_DeleteActor(BattleViewCellActor *work, int index);
void BattleViewCellActor_StartMove(BattleViewCellActor *work, int index, int type, CellActorPosition *pos, int frames,
                                   int wait, int count);
void BattleViewCellActor_StartScale(BattleViewCellActor *work, int index, int type, VecFx32 *scale, int frames,
                                    int wait, int count);
void BattleViewCellActor_SetAnimSequence(BattleViewCellActor *work, int index, int sequence);
void BattleViewCellActor_StartPaletteFade(BattleViewCellActor *work, int index, u8 start, u8 end, s8 delay, u16 color);
BOOL BattleViewCellActor_IsPopupShowing(BattleViewCellActor *work);
void BattleViewCellActor_ShowPopup(BattleViewCellActor *work, int number, Font *font);

#endif // POKEBW2_BATTLE_VIEW_VIEW_CELL_ACTOR_H
