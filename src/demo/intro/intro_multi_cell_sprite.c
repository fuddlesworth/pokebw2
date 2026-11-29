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
    MULTI_CELL_SPRITE *multiCellSprite;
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
    IntroMultiCellSprite *multiCellSprite =
        GFL_HeapAllocate(heapId, sizeof(IntroMultiCellSprite), TRUE, "intro_mcss.c", 98);

    multiCellSprite->system = MultiCellSpriteSystem_Create(SPRITE_COUNT, heapId);
    multiCellSprite->heapId = heapId;
    if (mode != INTRO_MODE_PLAYER_NAMED && mode != INTRO_MODE_RIVAL_NAMED) {
        MultiCellSpriteSystem_SetTexBase(multiCellSprite->system, 0x70000);
    }
    MultiCellSpriteSystem_SetPlttBase(multiCellSprite->system, 0x4000);
    MultiCellSpriteSystem_EnableOrtho(multiCellSprite->system);
    return multiCellSprite;
}

void IntroMultiCellSprite_Free(IntroMultiCellSprite *multiCellSprite) {
    int i;

    for (i = 0; i < SPRITE_COUNT; i++) {
        if (multiCellSprite->sprites[i].multiCellSprite != NULL) {
            MultiCellSpriteSystem_Remove(multiCellSprite->system, multiCellSprite->sprites[i].multiCellSprite);
        }
    }
    MultiCellSpriteSystem_Free(multiCellSprite->system);
    GFL_HeapFree(multiCellSprite);
}

void IntroMultiCellSprite_Draw(IntroMultiCellSprite *multiCellSprite) {
    MultiCellSpriteSystem_Update(multiCellSprite->system);
    MultiCellSpriteSystem_Draw(multiCellSprite->system);
}

void IntroMultiCellSprite_Add(IntroMultiCellSprite *multiCellSprite, fx32 x, fx32 y, fx32 z,
                              const MultiCellSpriteLoadInfo *info, u8 index) {
    VecFx32 scale = sScale;

    multiCellSprite->sprites[index].multiCellSprite = MultiCellSpriteSystem_Add(multiCellSprite->system, x, y, z, info);
    MultiCellSprite_SetScale(multiCellSprite->sprites[index].multiCellSprite, &scale);
    multiCellSprite->sprites[index].animationEnded = FALSE;
    multiCellSprite->sprites[index].restartAtEnd = TRUE;
    MultiCellSprite_SetAnimationEndCallback(multiCellSprite->sprites[index].multiCellSprite,
                                            (u32)&multiCellSprite->sprites[index], IntroMultiCellSprite_OnAnimationEnd,
                                            0);
}

void IntroMultiCellSprite_AddPokemon(IntroMultiCellSprite *multiCellSprite, fx32 x, fx32 y, fx32 z, u32 species,
                                     u8 index) {
    MultiCellSpriteLoadInfo info;
    VecFx32 scale = sPokemonScale;
    PartyPkm *pkm = PokemonParty_NewTempPkm(species, 0, 0, multiCellSprite->heapId);

    SetupPokemonLoaderByPartyPkm(pkm, &info, 0);
    GFL_HeapFree(pkm);
    multiCellSprite->sprites[index].multiCellSprite =
        MultiCellSpriteSystem_Add(multiCellSprite->system, x, y, z, &info);
    MultiCellSprite_SetScale(multiCellSprite->sprites[index].multiCellSprite, &scale);
    MultiCellSprite_PauseAnimation(multiCellSprite->sprites[index].multiCellSprite);
    multiCellSprite->sprites[index].animationEnded = FALSE;
    multiCellSprite->sprites[index].restartAtEnd = TRUE;
    multiCellSprite->idleTimer = GFL_RandomMTRange(5) * 20 + 200;
    MultiCellSprite_SetAnimationEndCallback(multiCellSprite->sprites[index].multiCellSprite,
                                            (u32)&multiCellSprite->sprites[index], IntroMultiCellSprite_OnAnimationEnd,
                                            0);
}

void IntroMultiCellSprite_SetVisible(IntroMultiCellSprite *multiCellSprite, BOOL visible, u8 index) {
    if (visible == TRUE) {
        MultiCellSprite_Show(multiCellSprite->sprites[index].multiCellSprite);
    } else {
        MultiCellSprite_Hide(multiCellSprite->sprites[index].multiCellSprite);
    }
}

void IntroMultiCellSprite_SetAnimation(IntroMultiCellSprite *multiCellSprite, u8 index, u32 animation,
                                       BOOL restartAtEnd) {
    MultiCellSprite_SetAnimation(multiCellSprite->sprites[index].multiCellSprite, animation);
    MultiCellSprite_ResumeAnimation(multiCellSprite->sprites[index].multiCellSprite);
    multiCellSprite->sprites[index].animationEnded = FALSE;
    multiCellSprite->sprites[index].restartAtEnd = restartAtEnd;
    MultiCellSprite_SetAnimationEndCallback(multiCellSprite->sprites[index].multiCellSprite,
                                            (u32)&multiCellSprite->sprites[index], IntroMultiCellSprite_OnAnimationEnd,
                                            0);
}

BOOL IntroMultiCellSprite_IsAnimationEnded(IntroMultiCellSprite *multiCellSprite, u8 index) {
    return multiCellSprite->sprites[index].animationEnded;
}

void IntroMultiCellSprite_ClearAnimationEnded(IntroMultiCellSprite *multiCellSprite, u8 index) {
    multiCellSprite->sprites[index].animationEnded = FALSE;
}

void IntroMultiCellSprite_SetAlpha(IntroMultiCellSprite *multiCellSprite, u8 index, u32 alpha) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0, (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG3), 0,
                       0);
    if (alpha > 31) {
        alpha = 31;
    }
    MultiCellSprite_SetAlpha(multiCellSprite->sprites[index].multiCellSprite, alpha);
}

void IntroMultiCellSprite_SetFlipV(IntroMultiCellSprite *multiCellSprite, u8 index, BOOL enable) {
    if (enable) {
        MultiCellSprite_EnableFlipV(multiCellSprite->sprites[index].multiCellSprite);
    } else {
        MultiCellSprite_DisableFlipV(multiCellSprite->sprites[index].multiCellSprite);
    }
}

static void IntroMultiCellSprite_OnAnimationEnd(u32 param, fx32 frame) {
    IntroSprite *sprite = (IntroSprite *)param;

    sprite->animationEnded = TRUE;
    if (sprite->restartAtEnd == TRUE) {
        MultiCellSprite_RestartAnimation(sprite->multiCellSprite);
    }
}

// Moves a sprite along x by step, and returns TRUE once it has reached target
BOOL IntroMultiCellSprite_MoveX(IntroMultiCellSprite *multiCellSprite, u8 index, fx32 step, fx32 target) {
    VecFx32 position;
    BOOL reached;

    MultiCellSprite_GetPosition(multiCellSprite->sprites[index].multiCellSprite, &position);
    reached = TRUE;
    position.x += step;
    if (position.x != target) {
        if ((step > 0 && position.x > target) || (step < 0 && position.x < target)) {
            position.x = target;
        } else {
            reached = FALSE;
        }
    }
    MultiCellSprite_SetPosition(multiCellSprite->sprites[index].multiCellSprite, &position);
    if (multiCellSprite->sprites[index].animationEnded == TRUE) {
        MultiCellSprite_PauseAnimation(multiCellSprite->sprites[index].multiCellSprite);
    }
    return reached;
}

// Moves sprite 1 down y by step, and returns TRUE once it has reached min
BOOL IntroMultiCellSprite_DecreaseY(IntroMultiCellSprite *multiCellSprite, fx32 step, fx32 min) {
    VecFx32 position;
    BOOL reached;

    MultiCellSprite_GetPosition(multiCellSprite->sprites[INTRO_SPRITE_POKEMON].multiCellSprite, &position);
    position.y -= step;
    if (position.y <= min) {
        position.y = min;
        reached = TRUE;
    } else {
        reached = FALSE;
    }
    MultiCellSprite_SetPosition(multiCellSprite->sprites[INTRO_SPRITE_POKEMON].multiCellSprite, &position);
    return reached;
}

// Plays the animation of sprite 1 again every 200 to 280 frames, keeping it still in between
void IntroMultiCellSprite_Update(IntroMultiCellSprite *multiCellSprite) {
    if (multiCellSprite->sprites[INTRO_SPRITE_POKEMON].animationEnded) {
        if (multiCellSprite->idleTimer == 0) {
            multiCellSprite->idleTimer = GFL_RandomMTRange(5) * 20 + 200;
            IntroMultiCellSprite_SetAnimation(multiCellSprite, INTRO_SPRITE_POKEMON, 0, TRUE);
        } else {
            MultiCellSprite_PauseAnimation(multiCellSprite->sprites[INTRO_SPRITE_POKEMON].multiCellSprite);
            multiCellSprite->idleTimer--;
        }
    }
}
