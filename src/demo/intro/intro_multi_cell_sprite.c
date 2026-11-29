// The ROM names this file intro_mcss.c.
#include "types.h"
#include "demo/intro/intro.h"
#include "demo/intro/intro_script.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "nitro/hw.h"
#include "pml/pml_multi_cell_sprite.h"
#include "pml/pml_pokemon_party.h"

// The intro's sprites, drawn by MULTI_CELL_SPRITE

#define SPRITE_COUNT 8

typedef struct {
    MULTI_CELL_SPRITE *mcss;
    BOOL animationEnded;
    // Whether the animation goes back to its first frame when it ends
    BOOL restartAtEnd;
} IntroSprite;

struct IntroMultiCellSprite {
    HeapID heapId;
    MultiCellSpriteSystem *system;
    IntroSprite sprites[SPRITE_COUNT];
    // Frames until the Pokémon plays its animation again
    u32 idleTimer;
};

static void IntroMultiCellSprite_OnAnimationEnd(u32 param, fx32 frame);

static const VecFx32 sScale = { FX32_CONST(16), FX32_CONST(16), FX32_ONE };
// Pokémon face the other way
static const VecFx32 sPokemonScale = { -FX32_CONST(16), FX32_CONST(16), FX32_ONE };

IntroMultiCellSprite *IntroMultiCellSprite_Create(HeapID heapId, u32 mode) {
    IntroMultiCellSprite *mcss = GFL_HeapAllocate(heapId, sizeof(IntroMultiCellSprite), TRUE, "intro_mcss.c", 98);

    mcss->system = MCSSSys_Create(SPRITE_COUNT, heapId);
    mcss->heapId = heapId;
    if (mode != INTRO_MODE_PLAYER_NAMED && mode != INTRO_MODE_RIVAL_NAMED) {
        MCSSSys_SetTexBase(mcss->system, 0x70000);
    }
    MCSSSys_SetPlttBase(mcss->system, 0x4000);
    MCSSSys_EnableOrtho(mcss->system);
    return mcss;
}

void IntroMultiCellSprite_Free(IntroMultiCellSprite *mcss) {
    int i;

    for (i = 0; i < SPRITE_COUNT; i++) {
        if (mcss->sprites[i].mcss != NULL) {
            MCSSSys_Remove(mcss->system, mcss->sprites[i].mcss);
        }
    }
    MCSSSys_Free(mcss->system);
    GFL_HeapFree(mcss);
}

void IntroMultiCellSprite_Draw(IntroMultiCellSprite *mcss) {
    MCSSSys_Update(mcss->system);
    MCSSSys_Draw(mcss->system);
}

void IntroMultiCellSprite_Add(IntroMultiCellSprite *mcss, fx32 x, fx32 y, fx32 z, const MCSSLoadInfo *info, u8 index) {
    VecFx32 scale = sScale;

    mcss->sprites[index].mcss = MCSSSys_Add(mcss->system, x, y, z, info);
    MCSS_SetScale(mcss->sprites[index].mcss, &scale);
    mcss->sprites[index].animationEnded = FALSE;
    mcss->sprites[index].restartAtEnd = TRUE;
    MCSS_SetAnimationEndCallback(mcss->sprites[index].mcss, (u32)&mcss->sprites[index],
                                 IntroMultiCellSprite_OnAnimationEnd, 0);
}

void IntroMultiCellSprite_AddPokemon(IntroMultiCellSprite *mcss, fx32 x, fx32 y, fx32 z, u32 species, u8 index) {
    MCSSLoadInfo info;
    VecFx32 scale = sPokemonScale;
    PartyPkm *pkm = PokeParty_NewTempPkm(species, 0, 0, mcss->heapId);

    SetupPokemonLoaderByPartyPkm(pkm, &info, 0);
    GFL_HeapFree(pkm);
    mcss->sprites[index].mcss = MCSSSys_Add(mcss->system, x, y, z, &info);
    MCSS_SetScale(mcss->sprites[index].mcss, &scale);
    MCSS_PauseAnimation(mcss->sprites[index].mcss);
    mcss->sprites[index].animationEnded = FALSE;
    mcss->sprites[index].restartAtEnd = TRUE;
    mcss->idleTimer = GFL_RandomMTRange(5) * 20 + 200;
    MCSS_SetAnimationEndCallback(mcss->sprites[index].mcss, (u32)&mcss->sprites[index],
                                 IntroMultiCellSprite_OnAnimationEnd, 0);
}

void IntroMultiCellSprite_SetVisible(IntroMultiCellSprite *mcss, BOOL visible, u8 index) {
    if (visible == TRUE) {
        MCSS_Show(mcss->sprites[index].mcss);
    } else {
        MCSS_Hide(mcss->sprites[index].mcss);
    }
}

void IntroMultiCellSprite_SetAnimation(IntroMultiCellSprite *mcss, u8 index, u32 animation, BOOL restartAtEnd) {
    MCSS_SetAnimation(mcss->sprites[index].mcss, animation);
    MCSS_ResumeAnimation(mcss->sprites[index].mcss);
    mcss->sprites[index].animationEnded = FALSE;
    mcss->sprites[index].restartAtEnd = restartAtEnd;
    MCSS_SetAnimationEndCallback(mcss->sprites[index].mcss, (u32)&mcss->sprites[index],
                                 IntroMultiCellSprite_OnAnimationEnd, 0);
}

BOOL IntroMultiCellSprite_IsAnimationEnded(IntroMultiCellSprite *mcss, u8 index) {
    return mcss->sprites[index].animationEnded;
}

void IntroMultiCellSprite_ClearAnimationEnded(IntroMultiCellSprite *mcss, u8 index) {
    mcss->sprites[index].animationEnded = FALSE;
}

void IntroMultiCellSprite_SetAlpha(IntroMultiCellSprite *mcss, u8 index, u32 alpha) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0, (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG3), 0,
                       0);
    if (alpha > 31) {
        alpha = 31;
    }
    MCSS_SetAlpha(mcss->sprites[index].mcss, alpha);
}

void IntroMultiCellSprite_SetFlipV(IntroMultiCellSprite *mcss, u8 index, BOOL enable) {
    if (enable) {
        MCSS_EnableFlipV(mcss->sprites[index].mcss);
    } else {
        MCSS_DisableFlipV(mcss->sprites[index].mcss);
    }
}

static void IntroMultiCellSprite_OnAnimationEnd(u32 param, fx32 frame) {
    IntroSprite *sprite = (IntroSprite *)param;

    sprite->animationEnded = TRUE;
    if (sprite->restartAtEnd == TRUE) {
        MCSS_RestartAnimation(sprite->mcss);
    }
}

// Moves a sprite along x by step, and returns TRUE once it has reached target
BOOL IntroMultiCellSprite_MoveX(IntroMultiCellSprite *mcss, u8 index, fx32 step, fx32 target) {
    VecFx32 position;
    BOOL reached;

    MCSS_GetPosition(mcss->sprites[index].mcss, &position);
    reached = TRUE;
    position.x += step;
    if (position.x != target) {
        if ((step > 0 && position.x > target) || (step < 0 && position.x < target)) {
            position.x = target;
        } else {
            reached = FALSE;
        }
    }
    MCSS_SetPosition(mcss->sprites[index].mcss, &position);
    if (mcss->sprites[index].animationEnded == TRUE) {
        MCSS_PauseAnimation(mcss->sprites[index].mcss);
    }
    return reached;
}

// Moves sprite 1 down y by step, and returns TRUE once it has reached min
BOOL IntroMultiCellSprite_DecreaseY(IntroMultiCellSprite *mcss, fx32 step, fx32 min) {
    VecFx32 position;
    BOOL reached;

    MCSS_GetPosition(mcss->sprites[INTRO_SPRITE_POKEMON].mcss, &position);
    position.y -= step;
    if (position.y <= min) {
        position.y = min;
        reached = TRUE;
    } else {
        reached = FALSE;
    }
    MCSS_SetPosition(mcss->sprites[INTRO_SPRITE_POKEMON].mcss, &position);
    return reached;
}

// Plays the animation of sprite 1 again every 200 to 280 frames, keeping it still in between
void IntroMultiCellSprite_Update(IntroMultiCellSprite *mcss) {
    if (mcss->sprites[INTRO_SPRITE_POKEMON].animationEnded) {
        if (mcss->idleTimer == 0) {
            mcss->idleTimer = GFL_RandomMTRange(5) * 20 + 200;
            IntroMultiCellSprite_SetAnimation(mcss, INTRO_SPRITE_POKEMON, 0, TRUE);
        } else {
            MCSS_PauseAnimation(mcss->sprites[INTRO_SPRITE_POKEMON].mcss);
            mcss->idleTimer--;
        }
    }
}
