// The ROM names this file pokemontrade_mcss.c.
#include "types.h"
#include "communication/pokemon_trade/pokemon_trade_local.h"
#include "communication/pokemon_trade/pokemon_trade_multi_cell_sprite.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "pml/pml_multi_cell_sprite.h"
#include "system/sound/sound_system.h"

// The sounds of the trade's animation and the moves of the Pokémon's sprites across the screen

// A sound and the frame of the animation it plays at
typedef struct {
    u32 se;
    int frame;
} TradeSoundCue;

static void PokemonTradeNegotiation_PlaySeByEvent(int frame, PokemonTradeWork *work);
static fx32 TradeMultiCellSpriteMove_Interpolate(fx32 start, fx32 end, TradeMultiCellSpriteMove *move, BOOL bounce);
static void TradeMultiCellSpriteMove_FollowPath(TradeMultiCellSpriteMove *move, PokemonTradeWork *work);

void PokemonTradeNegotiation_PlaySeByKeyA(int frame) {
    TradeSoundCue cues[] = {
        { SEQ_SE_W554_PAKIN, 1 },   { SEQ_SE_BOWA2, 4 },       { SEQ_SE_KON, 29 },         { SEQ_SE_KON, 45 },
        { SEQ_SE_KON, 56 },         { SEQ_SE_KON, 63 },        { SEQ_SE_TDEMO_001, 17 },   { SEQ_SE_TDEMO_002, 107 },
        { SEQ_SE_W028_02, 152 },    { SEQ_SE_TDEMO_006, 266 }, { SEQ_SE_TDEMO_007, 350 },  { SEQ_SE_TDEMO_008, 636 },
        { SEQ_SE_TDEMO_009, 650 },  { SEQ_SE_TDEMO_010, 694 }, { SEQ_SE_TDEMO_011, 857 },  { SEQ_SE_TDEMO_001, 858 },
        { SEQ_SE_TDEMO_009, 896 },  { SEQ_SE_KON, 1048 },      { SEQ_SE_KON, 1068 },       { SEQ_SE_KON, 1082 },
        { SEQ_SE_KON, 1092 },       { SEQ_SE_KON, 1103 },      { SEQ_SE_TDEMO_004, 1123 }, { SEQ_SE_BOWA2, 1166 },
        { SEQ_SE_TDEMO_001, 1159 },
    };
    u32 i;
    for (i = 0; i < NELEMS(cues); i++) {
        if (frame == cues[i].frame) {
            GFL_SoundSEPlay(cues[i].se);
        }
    }
}

void PokemonTradeNegotiation_PlaySeByKeyB(int frame) {
    TradeSoundCue cues[] = {
        { SEQ_SE_W554_PAKIN, 32 }, { SEQ_SE_BOWA2, 33 },      { SEQ_SE_KON, 38 },        { SEQ_SE_KON, 45 },
        { SEQ_SE_KON, 56 },        { SEQ_SE_KON, 64 },        { SEQ_SE_TDEMO_001, 30 },  { SEQ_SE_W028_02, 110 },
        { SEQ_SE_TDEMO_009, 130 }, { SEQ_SE_TDEMO_002, 241 }, { SEQ_SE_TDEMO_003, 320 }, { SEQ_SE_W054_01, 364 },
        { SEQ_SE_W179_02, 409 },   { SEQ_SE_W307_03, 484 },   { SEQ_SE_KON, 494 },       { SEQ_SE_KON, 514 },
        { SEQ_SE_KON, 528 },       { SEQ_SE_KON, 538 },       { SEQ_SE_KON, 547 },       { SEQ_SE_TDEMO_004, 569 },
        { SEQ_SE_TDEMO_005, 615 }, { SEQ_SE_TDEMO_001, 605 },
    };
    u32 i;
    for (i = 0; i < NELEMS(cues); i++) {
        if (frame == cues[i].frame) {
            GFL_SoundSEPlay(cues[i].se);
        }
    }
}

static void PokemonTradeNegotiation_PlaySeByEvent(int frame, PokemonTradeWork *work) {
    TradeSoundCue cues[] = {
        { SEQ_SE_DANSA, 1 },
        { SEQ_SE_SYS_83, 13 },
    };
    TradeSoundCue bounceCues[] = {
        { SEQ_SE_DANSA, 1 },   { SEQ_SE_SYS_83, 13 }, { SEQ_SE_DANSA, 15 },
        { SEQ_SE_SYS_83, 25 }, { SEQ_SE_DANSA, 27 },  { SEQ_SE_SYS_83, 39 },
    };
    u32 i;
    if (work->sentPkmNoBounce == 0) {
        if (work->sentPkmReturns == 0) {
            for (i = 0; i < NELEMS(cues); i++) {
                if (frame == cues[i].frame) {
                    GFL_SoundSEPlay(cues[i].se);
                }
            }
        } else {
            for (i = 0; i < NELEMS(bounceCues); i++) {
                if (frame == bounceCues[i].frame) {
                    GFL_SoundSEPlay(bounceCues[i].se);
                }
            }
        }
    }
}

void TradeMultiCellSpriteMove_Start(TradeMultiCellSpriteMove *move, int duration, const VecFx32 *end) {
    VecFx32 start;
    MultiCellSprite_GetPosition(move->multiCellSprite, &start);
    move->frame = 0;
    move->duration = duration;
    MI_CpuCopy8(end, &move->end, sizeof(VecFx32));
    MI_CpuCopy8(&start, &move->start, sizeof(VecFx32));
}

TradeMultiCellSpriteMove *TradeMultiCellSpriteMove_Create(MULTI_CELL_SPRITE *multiCellSprite, int duration,
                                                          const VecFx32 *end, HeapID heapId) {
    TradeMultiCellSpriteMove *move =
        GFL_HeapAllocate(heapId, sizeof(TradeMultiCellSpriteMove), TRUE, "pokemontrade_mcss.c", 210);
    move->multiCellSprite = multiCellSprite;
    TradeMultiCellSpriteMove_Start(move, duration, end);
    move->unkC = 0;
    return move;
}

TradeMultiCellSpriteMove *TradeMultiCellSpriteMove_CreateWithPath(MULTI_CELL_SPRITE *multiCellSprite, int duration,
                                                                  const VecFx32 *end, const VecFx32 *path,
                                                                  HeapID heapId) {
    TradeMultiCellSpriteMove *move =
        GFL_HeapAllocate(heapId, sizeof(TradeMultiCellSpriteMove), TRUE, "pokemontrade_mcss.c", 231);
    move->multiCellSprite = multiCellSprite;
    TradeMultiCellSpriteMove_Start(move, duration, end);
    move->unkC = 0;
    move->path = path;
    return move;
}

static fx32 TradeMultiCellSpriteMove_Interpolate(fx32 start, fx32 end, TradeMultiCellSpriteMove *move, BOOL bounce) {
    fx32 step = (end - start) / move->duration;
    fx32 pos = start + step * move->frame;
    if (move->bounce != 0 && bounce) {
        pos = end + FX_SinIdx(move->angle) * 8;
    }
    return pos;
}

static void TradeMultiCellSpriteMove_FollowPath(TradeMultiCellSpriteMove *move, PokemonTradeWork *work) {
    VecFx32 pos;
    const VecFx32 *offset = &move->path[move->frame];
    pos.x = offset->x + move->start.x;
    pos.y = offset->y + move->start.y;
    pos.z = offset->z + move->start.z;
    MultiCellSprite_SetPosition(move->multiCellSprite, &pos);
    PokemonTradeNegotiation_PlaySeByEvent(move->frame, work);
}

void TradeMultiCellSpriteMove_Update(TradeMultiCellSpriteMove *move, PokemonTradeWork *work) {
    VecFx32 pos;
    VecFx32 current;
    if (move != NULL) {
        move->frame++;
        if (move->duration >= move->frame) {
            if (move->duration != move->frame) {
                if (move->path != NULL) {
                    TradeMultiCellSpriteMove_FollowPath(move, work);
                    return;
                }
                MultiCellSprite_GetPosition(move->multiCellSprite, &current);
                pos.x = TradeMultiCellSpriteMove_Interpolate(move->start.x, move->end.x, move, FALSE);
                if (move->bounce != 0) {
                    move->angle -= (u16)(int)((f32)(current.x - pos.x) / FX32_ONE * 374.0f);
                }
                pos.y = TradeMultiCellSpriteMove_Interpolate(move->start.y, move->end.y, move, TRUE);
                pos.z = TradeMultiCellSpriteMove_Interpolate(move->start.z, move->end.z, move, FALSE);
                MultiCellSprite_SetPosition(move->multiCellSprite, &pos);
            } else {
                MultiCellSprite_SetPosition(move->multiCellSprite, &move->end);
            }
        }
    }
}

void TradeMultiCellSpriteMove_StopAnimation(PokemonTradeWork *work) {
    MultiCellSprite_PauseAnimation(work->multiCellSprite[0]);
    work->demoAnimDone = 1;
}

void TradeMultiCellSpriteMove_Free(TradeMultiCellSpriteMove *move) {
    if (move != NULL) {
        GFL_HeapFree(move);
    }
}
