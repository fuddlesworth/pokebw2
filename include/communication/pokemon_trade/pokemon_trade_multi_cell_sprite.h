#ifndef POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_MULTI_CELL_SPRITE_H
#define POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_MULTI_CELL_SPRITE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "pml/pml_multi_cell_sprite.h"
#include "struct_decls.h"

// A Pokémon's sprite moving to a place over some frames, straight, bouncing or along a path of offsets
struct TradeMcssMove {
    MULTI_CELL_SPRITE *multiCellSprite;
    int duration;
    int frame;
    u32 unkC;
    u8 padding10[4];
    u16 angle;
    u16 bounce;
    u8 padding18[4];
    VecFx32 start;
    VecFx32 end;
    const VecFx32 *path;
};

// The sounds of the animations, at each frame
void PokemonTradeNegotiation_PlaySeByKeyA(int frame);
void PokemonTradeNegotiation_PlaySeByKeyB(int frame);
void TradeMultiCellSpriteMove_Start(TradeMcssMove *move, int duration, const VecFx32 *end);
TradeMcssMove *TradeMultiCellSpriteMove_Create(MULTI_CELL_SPRITE *multiCellSprite, int duration, const VecFx32 *end,
                                               HeapID heapId);
TradeMcssMove *TradeMultiCellSpriteMove_CreateWithPath(MULTI_CELL_SPRITE *multiCellSprite, int duration,
                                                       const VecFx32 *end, const VecFx32 *path, HeapID heapId);
void TradeMultiCellSpriteMove_Update(TradeMcssMove *move, PokemonTradeWork *work);
void TradeMultiCellSpriteMove_StopAnimation(PokemonTradeWork *work);
void TradeMultiCellSpriteMove_Free(TradeMcssMove *move);

#endif // POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_MULTI_CELL_SPRITE_H
