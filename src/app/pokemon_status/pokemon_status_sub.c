// The ROM names this file p_sta_sub.c.
#include "app/pokemon_status/pokemon_status_local.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/ui/ui_app_menu_common.h"

// The bottom screen of the summary screen: the Pokémon's sprite, which turns around when touched and bounces, hops or
// spins after a swipe or a circle drawn on it, its name, level, held item, ball, markings and status. The names of the
// fields and functions are guesses

// The icons below the sprite: the markings, then the shiny star and the Pokérus face
#define MARKING_COUNT 6
enum {
    PSTA_SUB_ICON_SHINY = MARKING_COUNT,
    PSTA_SUB_ICON_POKERUS,
    PSTA_SUB_ICON_COUNT,
};

// The direction of a circle drawn on the sprite
enum {
    PSTA_SUB_CIRCLE_NONE,
    PSTA_SUB_CIRCLE_CLOCKWISE,
    PSTA_SUB_CIRCLE_COUNTERCLOCKWISE,
};

// What the sprite is doing
enum {
    PSTA_SUB_FRONT,
    PSTA_SUB_TURN_TO_BACK,
    PSTA_SUB_BACK,
    PSTA_SUB_TURN_TO_FRONT,
};

// The animations a gesture starts
enum {
    PSTA_SUB_ANIM_NONE,
    PSTA_SUB_ANIM_SWIPE_X,
    PSTA_SUB_ANIM_SWIPE_Y,
    PSTA_SUB_ANIM_CIRCLE,
    PSTA_SUB_ANIM_SWIPE_X_END,
    PSTA_SUB_ANIM_SWIPE_Y_END,
    PSTA_SUB_ANIM_CIRCLE_END,
};

// The directions of a stroke
enum {
    PSTA_SUB_DIRECTION_NONE,
    PSTA_SUB_DIRECTION_RIGHT,
    PSTA_SUB_DIRECTION_DOWN,
    PSTA_SUB_DIRECTION_LEFT,
    PSTA_SUB_DIRECTION_UP,
};

#define LAP_COUNT 5

// A gesture drawn on the sprite: how many strokes, how long the current one has taken, where it began and which way
// it goes
typedef struct {
    u8 count;
    u8 frames;
    u8 startX;
    u8 startY;
    u32 dir;
} PokemonStatusSubGesture;

struct PokemonStatusSubWork {
    MULTI_CELL_SPRITE *multiCellSprite[2];
    u32 state;
    BOOL frontShown;
    BOOL noBounce;
    u32 weight;
    BmpWindow *nameWindow;
    BmpWindow *itemWindow;
    CellActor *ballIcon;
    // The six markings, the shiny star and the Pokérus mark
    CellActor *icons[PSTA_SUB_ICON_COUNT];
    CellActor *pokerusIcon;
    CellActor *statusIcon;
    VecFx32 bounceOffset;
    BOOL gestureDone;
    u32 anim;
    u16 animTimeout;
    u16 animFrame;
    u16 animStep;
    u16 spinSpeed;
    u16 spinTarget;
    BOOL isTouching;
    u32 lastTouchX;
    u32 lastTouchY;
    PokemonStatusSubGesture swipeX;
    PokemonStatusSubGesture swipeY;
    PokemonStatusSubGesture circle;
    u32 circleDirection;
    u8 lapFrames[LAP_COUNT];
    u8 lapTimer;
    u8 lapIndex;
    u8 turnTimer;
};

static void PokemonStatusSub_PrintInfo(PokemonStatusWork *work, PokemonStatusSubWork *sub, BoxPkm *pkm);
static void PokemonStatusSub_UpdateAnim(PokemonStatusWork *work, PokemonStatusSubWork *sub);
// The steps of the swipe: out to the right and back, then out to the left and back
enum {
    SWIPE_RIGHT_OUT,
    SWIPE_RIGHT_BACK,
    SWIPE_LEFT_OUT,
    SWIPE_LEFT_BACK,
};

static void PokemonStatusSub_StartAnim(PokemonStatusWork *work, PokemonStatusSubWork *sub);
static BOOL PokemonStatusSub_CheckGesture(PokemonStatusWork *work, PokemonStatusSubWork *sub,
                                          PokemonStatusSubGesture *gesture);
static BOOL PokemonStatusSub_AnimSwipeX(PokemonStatusWork *work, PokemonStatusSubWork *sub);
static BOOL PokemonStatusSub_AnimSwipeY(PokemonStatusWork *work, PokemonStatusSubWork *sub);
static BOOL PokemonStatusSub_AnimCircle(PokemonStatusWork *work, PokemonStatusSubWork *sub, BOOL spinning);
static void PokemonStatusSub_HandleTouch(PokemonStatusWork *work, PokemonStatusSubWork *sub);
static void PokemonStatusSub_HandleMarkings(PokemonStatusWork *work, PokemonStatusSubWork *sub);
static void PokemonStatusSub_TrackGestures(PokemonStatusWork *work, PokemonStatusSubWork *sub);
static void PokemonStatusSub_ResetGesture(PokemonStatusSubGesture *gesture, u32 x, u32 y);
static void PokemonStatusSub_AdvanceGesture(PokemonStatusSubGesture *gesture, u32 x, u32 y, u32 dir);
static void PokemonStatusSub_CountLap(PokemonStatusWork *work, PokemonStatusSubWork *sub, BOOL lap);
static void PokemonStatusSub_CreateSprites(PokemonStatusWork *work, PokemonStatusSubWork *sub, BoxPkm *pkm);
static void PokemonStatusSub_RemoveSprites(PokemonStatusWork *work, PokemonStatusSubWork *sub);
static void PokemonStatusSub_SetBounce(PokemonStatusWork *work, PokemonStatusSubWork *sub, fx32 bounce);
static void PokemonStatusSub_SetSpritePosition(PokemonStatusWork *work, PokemonStatusSubWork *sub, const VecFx32 *pos);
static void PokemonStatusSub_AdjustForSpecies(PokemonStatusWork *work, PokemonStatusSubWork *sub, VecFx32 *size,
                                              VecFx32 *scale);

PokemonStatusSubWork *PokemonStatusSub_Create(PokemonStatusWork *work) {
    PokemonStatusSubWork *sub = GFL_HeapAllocate(work->heapId, sizeof(PokemonStatusSubWork), TRUE, "p_sta_sub.c", 280);

    sub->multiCellSprite[0] = NULL;
    sub->multiCellSprite[1] = NULL;
    sub->isTouching = FALSE;
    sub->frontShown = TRUE;
    sub->state = PSTA_SUB_FRONT;
    sub->anim = PSTA_SUB_ANIM_NONE;
    return sub;
}

void PokemonStatusSub_Free(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    GFL_HeapFree(sub);
}

void PokemonStatusSub_Main(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    if (sub->state == PSTA_SUB_FRONT || sub->state == PSTA_SUB_BACK) {
        PokemonStatusSub_HandleTouch(work, sub);
        PokemonStatusSub_HandleMarkings(work, sub);
        PokemonStatusSub_UpdateAnim(work, sub);
    } else if (sub->state == PSTA_SUB_TURN_TO_FRONT) {
        static const fx32 turnShift = FX32_CONST(25);
        VecFx32 target = { FX32_CONST(-41), 0, FX32_CONST(101) };
        VecFx32 scale = { FX32_ONE, FX32_CONST(2.2), FX32_ONE };
        VecFx32 offset = { 0, 0, 0 };

        sub->turnTimer++;
        if (sub->turnTimer > 5 && sub->frontShown == FALSE) {
            MultiCellSprite_Show(sub->multiCellSprite[0]);
            MultiCellSprite_Hide(sub->multiCellSprite[1]);
            sub->frontShown = TRUE;
        }
        if (sub->turnTimer >= 10) {
            PokemonStatusSub_SetBounce(work, sub, 0);
            sub->state = PSTA_SUB_FRONT;
        } else {
            target.x = turnShift * sub->turnTimer / 10 - FX32_CONST(66);
            offset.y = FX_SinIdx((u16)(sub->turnTimer * 0x8000 / 10)) * 32;
            if (sub->noBounce == TRUE) {
                offset.y = 0;
            }
            PokemonStatusSub_SetBounce(work, sub, offset.y);
        }
        MultiCellSprite_SetPositionOffset(sub->multiCellSprite[0], &offset);
        MultiCellSprite_SetPositionOffset(sub->multiCellSprite[1], &offset);
        MultiCellSprite_SetShadowScale(sub->multiCellSprite[0], &scale);
        GFL_G3DCameraSetLookatPosition(work->camera, &target);
        GFL_G3DCameraFlush(work->camera);
    } else if (sub->state == PSTA_SUB_TURN_TO_BACK) {
        VecFx32 target = { FX32_CONST(-66), 0, FX32_CONST(101) };
        VecFx32 scale = { FX32_CONST(1.8), FX32_CONST(2.5), FX32_ONE };

        sub->turnTimer++;
        if (sub->turnTimer < 3) {
            fx32 scaleXs[2] = { FX32_CONST(1.2), FX32_CONST(1.4) };
            fx32 scaleYs[2] = { FX32_CONST(2.2), FX32_CONST(2.3) };
            fx32 targetXs[2] = { FX32_CONST(-57), FX32_CONST(-60) };
            u8 frame = sub->turnTimer - 1;

            scale.x = scaleXs[frame];
            scale.y = scaleYs[frame];
            target.x = targetXs[frame];
            GFL_G3DCameraSetLookatPosition(work->camera, &target);
            GFL_G3DCameraFlush(work->camera);
            MultiCellSprite_SetShadowScale(sub->multiCellSprite[0], &scale);
        } else {
            MultiCellSprite_Hide(sub->multiCellSprite[0]);
            MultiCellSprite_Show(sub->multiCellSprite[1]);
            MultiCellSprite_SetShadowScale(sub->multiCellSprite[1], &scale);
            GFL_G3DCameraSetLookatPosition(work->camera, &target);
            GFL_G3DCameraFlush(work->camera);
            sub->frontShown = FALSE;
            sub->state = PSTA_SUB_BACK;
            sub->isTouching = FALSE;
        }
    }
}

void PokemonStatusSub_LoadResources(PokemonStatusWork *work, PokemonStatusSubWork *sub, ArcTool *arc) {
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 64, 2, 0, 0, FALSE, work->heapId);
}

void PokemonStatusSub_FreeResources(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    PokemonStatusSub_Unload(work, sub);
}

// The markings, the shiny star and the Pokérus mark
static const u8 sIconXs[PSTA_SUB_ICON_COUNT] = { 179, 190, 201, 212, 223, 234, 152, 160 };
static const u8 sIconSequences[PSTA_SUB_ICON_COUNT] = { 0, 2, 4, 6, 8, 10, 12, 13 };

void PokemonStatusSub_CreateActors(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    static const u8 iconY = 127;
    static const u8 defaultSequence = 0;
    CellActorSetup ballSetup;
    CellActorSetup iconSetup;
    CellActorSetup pokerusSetup;
    CellActorSetup statusSetup;
    u8 i;

    ballSetup.x = 168;
    ballSetup.y = 8;
    ballSetup.priority = 10;
    ballSetup.bgPriority = 1;
    ballSetup.sequence = defaultSequence;
    sub->ballIcon = CellActor_Create(work->actorUnit, work->clResources[PSTA_RESOURCE_CHAR(2)],
                                     work->clResources[PSTA_RESOURCE_PLTT(1)], work->clResources[PSTA_RESOURCE_CELL(2)],
                                     &ballSetup, 0, work->heapId);
    CellActor_SetVisible(sub->ballIcon, FALSE);
    iconSetup.y = iconY;
    iconSetup.priority = 10;
    iconSetup.bgPriority = 1;
    for (i = 0; i < PSTA_SUB_ICON_COUNT; i++) {
        iconSetup.x = sIconXs[i];
        iconSetup.sequence = sIconSequences[i];
        sub->icons[i] = CellActor_Create(work->actorUnit, work->clResources[PSTA_RESOURCE_CHAR(3)],
                                         work->clResources[PSTA_RESOURCE_PLTT(2)],
                                         work->clResources[PSTA_RESOURCE_CELL(3)], &iconSetup, 0, work->heapId);
        CellActor_SetVisible(sub->icons[i], TRUE);
    }
    pokerusSetup.x = 236;
    pokerusSetup.y = 26;
    pokerusSetup.priority = 10;
    pokerusSetup.bgPriority = 1;
    pokerusSetup.sequence = defaultSequence;
    sub->pokerusIcon = CellActor_Create(work->actorUnit, work->clResources[PSTA_RESOURCE_CHAR(10)],
                                        work->clResources[PSTA_RESOURCE_PLTT(9)],
                                        work->clResources[PSTA_RESOURCE_CELL(9)], &pokerusSetup, 0, work->heapId);
    CellActor_SetVisible(sub->pokerusIcon, FALSE);
    statusSetup.x = 241;
    statusSetup.y = 31;
    statusSetup.priority = 10;
    statusSetup.bgPriority = 1;
    statusSetup.sequence = defaultSequence;
    sub->statusIcon = CellActor_Create(work->actorUnit, work->clResources[PSTA_RESOURCE_CHAR(11)],
                                       work->clResources[PSTA_RESOURCE_PLTT(10)],
                                       work->clResources[PSTA_RESOURCE_CELL(10)], &statusSetup, 0, work->heapId);
    CellActor_SetVisible(sub->statusIcon, FALSE);
}

void PokemonStatusSub_FreeActors(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    u8 i;

    CellActor_Delete(sub->statusIcon);
    CellActor_Delete(sub->pokerusIcon);
    for (i = 0; i < PSTA_SUB_ICON_COUNT; i++) {
        CellActor_Delete(sub->icons[i]);
    }
    CellActor_Delete(sub->ballIcon);
}

void PokemonStatusSub_Load(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    BoxPkm *pkm = PokemonStatus_GetBoxPkm(work);
    u32 species;
    PersonalData *personal;

    if (work->param->dataType == PSTATUS_DATA_PARTY) {
        sub->frontShown = PokemonParty_GetSlotExists(work->param->party, work->partyIndex);
    } else {
        sub->frontShown = TRUE;
    }
    if (work->isEgg == FALSE) {
        species = PML_PkmGetParam(pkm, PKM_PARAM_SPECIES, NULL);
        personal = PML_PersonalLoad(species, PML_PkmGetParam(pkm, PKM_PARAM_FORM, NULL), work->heapId);
        if (PML_PersonalGetParam(personal, PERSONAL_NO_BOUNCE) == TRUE) {
            sub->noBounce = TRUE;
        } else {
            sub->noBounce = FALSE;
        }
        sub->weight = PML_PersonalGetParam(personal, PERSONAL_WEIGHT);
        PML_PersonalFree(personal);
    } else {
        sub->noBounce = FALSE;
        sub->weight = 0;
    }
    sub->nameWindow = BmpWindow_CreateDynamic(1, 19, 0, 13, 4, 14, 1);
    sub->itemWindow = BmpWindow_CreateDynamic(1, 19, 17, 13, 4, 14, 1);
    PokemonStatusSub_PrintInfo(work, sub, pkm);
}

void PokemonStatusSub_Draw(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    BoxPkm *boxPkm = PokemonStatus_GetBoxPkm(work);
    PartyPkm *pkm = PokemonStatus_GetPartyPkm(work);
    BmpWindow *window;
    u32 ball;
    void *file;
    NNSG2dPaletteData *palette;
    NNSG2dCharacterData *chars;
    u32 markings;
    u8 i;
    u8 bit;

    PokemonStatusSub_CreateSprites(work, sub, boxPkm);
    window = sub->nameWindow;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
    window = sub->itemWindow;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));

    ball = PML_PkmGetParam(boxPkm, PKM_PARAM_POKEBALL, NULL);
    file = GFL_G2DIOReadNCLR(getUINarcIdx(), AppMenuCommon_GetBallPaletteFile(ball), &palette, work->heapId);
    CellActorSystem_ReplacePlttData(work->clResources[PSTA_RESOURCE_PLTT(1)], palette, 1);
    GFL_HeapFree(file);
    file = GFL_G2DIOReadBGNCGR(getUINarcIdx(), AppMenuCommon_GetBallCharFile(ball), FALSE, &chars, work->heapId);
    CellActorSystem_ReplaceCharData(work->clResources[PSTA_RESOURCE_CHAR(2)], chars);
    GFL_HeapFree(file);
    CellActor_SetVisible(sub->ballIcon, TRUE);

    markings = PML_PkmGetParam(boxPkm, PKM_PARAM_MARKINGS, NULL);
    for (i = 0, bit = 1; i < MARKING_COUNT; bit <<= 1, i++) {
        if (markings & bit) {
            CellActor_SetSequence(sub->icons[i], i * 2 + 1);
        } else {
            CellActor_SetSequence(sub->icons[i], i * 2);
        }
    }
    if (doesPokemonHavePokerus(boxPkm) == TRUE) {
        CellActor_SetVisible(sub->icons[PSTA_SUB_ICON_POKERUS], TRUE);
    } else {
        CellActor_SetVisible(sub->icons[PSTA_SUB_ICON_POKERUS], FALSE);
    }
    if (PML_PkmIsRare(boxPkm) == TRUE && work->isEgg == FALSE) {
        CellActor_SetVisible(sub->icons[PSTA_SUB_ICON_SHINY], TRUE);
    } else {
        CellActor_SetVisible(sub->icons[PSTA_SUB_ICON_SHINY], FALSE);
    }

    if (sub->frontShown == TRUE) {
        VecFx32 target = { FX32_CONST(-41), 0, FX32_CONST(101) };
        VecFx32 scale = { FX32_ONE, FX32_CONST(2.2), FX32_ONE };
        VecFx32 offset = { 0, 0, 0 };
        VecFx32 pos = { FX32_CONST(4.7), 0, FX32_CONST(-32) };

        MultiCellSprite_SetPositionOffset(sub->multiCellSprite[0], &offset);
        PokemonStatusSub_SetSpritePosition(work, sub, &pos);
        MultiCellSprite_SetShadowScale(sub->multiCellSprite[0], &scale);
        GFL_G3DCameraSetLookatPosition(work->camera, &target);
        GFL_G3DCameraFlush(work->camera);
        sub->state = PSTA_SUB_FRONT;
    } else {
        VecFx32 target = { FX32_CONST(-66), 0, FX32_CONST(101) };
        VecFx32 scale = { FX32_CONST(1.8), FX32_CONST(2.5), FX32_ONE };
        VecFx32 offset = { 0, 0, 0 };
        VecFx32 pos = { FX32_CONST(4.7), 0, FX32_CONST(-32) };

        MultiCellSprite_SetPositionOffset(sub->multiCellSprite[0], &offset);
        PokemonStatusSub_SetSpritePosition(work, sub, &pos);
        MultiCellSprite_SetShadowScale(sub->multiCellSprite[1], &scale);
        GFL_G3DCameraSetLookatPosition(work->camera, &target);
        GFL_G3DCameraFlush(work->camera);
        sub->state = PSTA_SUB_BACK;
    }

    if ((u8)GetStatusCond(pkm) != 0) {
        CellActor_SetSequence(sub->statusIcon, AppMenuCommon_GetStatusIcon(pkm));
        CellActor_SetVisible(sub->statusIcon, TRUE);
        CellActor_SetVisible(sub->pokerusIcon, FALSE);
    } else {
        CellActor_SetVisible(sub->statusIcon, FALSE);
        if (doesPokerusHaveDuration(boxPkm) == TRUE) {
            CellActor_SetVisible(sub->pokerusIcon, TRUE);
        } else {
            CellActor_SetVisible(sub->pokerusIcon, FALSE);
        }
    }

    {
        VecFx32 offset = { 0, 0, 0 };

        MultiCellSprite_SetPositionOffset(sub->multiCellSprite[0], &offset);
        MultiCellSprite_SetPositionOffset(sub->multiCellSprite[1], &offset);
    }
    sub->swipeX.count = 0;
    sub->swipeX.frames = 0;
    sub->swipeY.count = 0;
    sub->swipeY.frames = 0;
    sub->isTouching = FALSE;
    sub->anim = PSTA_SUB_ANIM_NONE;
    sub->circle.count = 0;
    sub->circle.frames = 0;
}

void PokemonStatusSub_Unload(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    if (work->param->dataType == PSTATUS_DATA_PARTY) {
        PokemonParty_SetSlotExists(work->param->party, work->shownPartyIndex, sub->frontShown);
    }
    BmpWindow_Free(sub->itemWindow);
    BmpWindow_Free(sub->nameWindow);
}

void PokemonStatusSub_Clear(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    PokemonStatusSub_RemoveSprites(work, sub);
    CellActor_SetVisible(sub->ballIcon, FALSE);
}

static void PokemonStatusSub_PrintInfo(PokemonStatusWork *work, PokemonStatusSubWork *sub, BoxPkm *pkm) {
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    StringBuf *str = GFL_StringBufCreate(32, work->heapId);
    StringBuf *name = GFL_StringBufCreate(32, work->heapId);
    StringBuf *format;
    u32 sex;

    PML_PkmGetParam(pkm, PKM_PARAM_NICKNAME, name);
    GFL_WordSetSetStringBuffer(wordSet, 0, name, 0, 1, 2);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData, 0);
    GFL_WordSetFormatStringBuffer(wordSet, str, format);
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(sub->nameWindow), 25, 1, str, work->font,
                          PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(name);
    GFL_StringBufFree(format);
    GFL_StringBufFree(str);
    GFL_WordSetSystemFree(wordSet);

    if (work->isEgg == FALSE && PML_PkmGetParam(pkm, PKM_PARAM_SHOW_SEX, NULL) == TRUE) {
        sex = PML_PkmGetParam(pkm, PKM_PARAM_SEX, NULL);
        if (sex == GENDER_MALE) {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData, 1);
            PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(sub->nameWindow), 89, 1, str, work->font,
                                  PRINT_COLOR(5, 6, 0));
            GFL_StringBufFree(str);
        } else if (sex == GENDER_FEMALE) {
            str = GFL_MessageDataLoadStringBufferNew(work->messageData, 2);
            PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(sub->nameWindow), 89, 1, str, work->font,
                                  PRINT_COLOR(3, 4, 0));
            GFL_StringBufFree(str);
        }
    }

    if (work->isEgg == FALSE) {
        wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
        str = GFL_StringBufCreate(16, work->heapId);
        WordSetNumber(wordSet, 0, PML_PkmGetLevel(pkm), 3, 0, 1);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData, 3);
        GFL_WordSetFormatStringBuffer(wordSet, str, format);
        PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(sub->nameWindow), 9, 17, str, work->font,
                              PRINT_COLOR(1, 2, 0));
        GFL_StringBufFree(format);
        GFL_StringBufFree(str);
        GFL_WordSetSystemFree(wordSet);
    }

    str = GFL_MessageDataLoadStringBufferNew(work->messageData, 4);
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(sub->itemWindow), 10, 1, str, work->font,
                          PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(str);

    wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    str = GFL_StringBufCreate(16, work->heapId);
    loadItemNameToStringBuffer(wordSet, 0, PML_PkmGetParam(pkm, PKM_PARAM_ITEM, NULL));
    format = GFL_MessageDataLoadStringBufferNew(work->messageData, 5);
    GFL_WordSetFormatStringBuffer(wordSet, str, format);
    PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(sub->itemWindow), 6, 17, str, work->font,
                          PRINT_COLOR(1, 2, 0));
    GFL_StringBufFree(format);
    GFL_StringBufFree(str);
    GFL_WordSetSystemFree(wordSet);
}

static void PokemonStatusSub_UpdateAnim(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    switch (sub->anim) {
    case PSTA_SUB_ANIM_NONE:
        if (sub->swipeX.count > 10) {
            sub->anim = PSTA_SUB_ANIM_SWIPE_X;
            PokemonStatusSub_StartAnim(work, sub);
        }
        if (sub->swipeY.count > 10) {
            sub->anim = PSTA_SUB_ANIM_SWIPE_Y;
            PokemonStatusSub_StartAnim(work, sub);
        }
        if (sub->circle.count > 20) {
            sub->anim = PSTA_SUB_ANIM_CIRCLE;
            PokemonStatusSub_StartAnim(work, sub);
        }
        break;
    case PSTA_SUB_ANIM_SWIPE_X:
        PokemonStatusSub_AnimSwipeX(work, sub);
        if (PokemonStatusSub_CheckGesture(work, sub, &sub->swipeX) == FALSE) {
            sub->anim = PSTA_SUB_ANIM_SWIPE_X_END;
        }
        break;
    case PSTA_SUB_ANIM_SWIPE_X_END:
        if (PokemonStatusSub_AnimSwipeX(work, sub) == TRUE) {
            sub->anim = PSTA_SUB_ANIM_NONE;
        }
        break;
    case PSTA_SUB_ANIM_SWIPE_Y:
        PokemonStatusSub_AnimSwipeY(work, sub);
        if (PokemonStatusSub_CheckGesture(work, sub, &sub->swipeY) == FALSE) {
            sub->anim = PSTA_SUB_ANIM_SWIPE_Y_END;
        }
        break;
    case PSTA_SUB_ANIM_SWIPE_Y_END:
        if (PokemonStatusSub_AnimSwipeY(work, sub) == TRUE) {
            sub->anim = PSTA_SUB_ANIM_NONE;
        }
        break;
    case PSTA_SUB_ANIM_CIRCLE:
        PokemonStatusSub_AnimCircle(work, sub, TRUE);
        if (PokemonStatusSub_CheckGesture(work, sub, &sub->circle) == FALSE) {
            sub->anim = PSTA_SUB_ANIM_CIRCLE_END;
        }
        break;
    case PSTA_SUB_ANIM_CIRCLE_END:
        if (PokemonStatusSub_AnimCircle(work, sub, FALSE) == TRUE) {
            MultiCellSprite_ResumeAnimation(sub->multiCellSprite[0]);
            sub->anim = PSTA_SUB_ANIM_NONE;
        }
        break;
    }
}

static void PokemonStatusSub_StartAnim(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    sub->gestureDone = TRUE;
    sub->animStep = SWIPE_RIGHT_OUT;
    sub->spinTarget = 0;
    sub->animFrame = 0;
    sub->spinSpeed = 0;
    sub->animTimeout = 0;
}

static BOOL PokemonStatusSub_CheckGesture(PokemonStatusWork *work, PokemonStatusSubWork *sub,
                                          PokemonStatusSubGesture *gesture) {
    if (gesture->count < 10) {
        sub->animTimeout++;
        if (sub->animTimeout > 24) {
            return FALSE;
        }
    } else {
        sub->animTimeout = 0;
    }
    return TRUE;
}

static BOOL PokemonStatusSub_AnimSwipeX(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    VecFx32 pos = { FX32_CONST(216), FX32_CONST(72), 0 };
    VecFx32 offset = { 0, 0, 0 };
    s16 sin;
    u8 width;
    int distance;

    if (sub->noBounce == FALSE) {
        sin = FX_SinIdx((u16)(sub->animFrame * 0x8000 / 15));
        offset.y = sin * 16 + FX32_CONST(work->happiness >> 6);
        PokemonStatusSub_SetBounce(work, sub, offset.y);
    } else {
        offset.y = 0;
        PokemonStatusSub_SetBounce(work, sub, offset.y);
    }
    width = (work->happiness >> 6) + 16;
    distance = sub->animFrame * width / 15;
    switch (sub->animStep) {
    case SWIPE_RIGHT_OUT:
        pos.x += FX32_CONST(distance);
        break;
    case SWIPE_RIGHT_BACK:
        pos.x += FX32_CONST(width - distance);
        break;
    case SWIPE_LEFT_OUT:
        pos.x -= FX32_CONST(distance);
        break;
    case SWIPE_LEFT_BACK:
        pos.x -= FX32_CONST(width - distance);
        break;
    }
    MultiCellSprite_SetPosition(sub->multiCellSprite[0], &pos);
    MultiCellSprite_SetPositionOffset(sub->multiCellSprite[0], &offset);
    sub->animFrame++;
    if (sub->animFrame > 15) {
        sub->animFrame = 0;
        sub->animStep++;
        if (sub->animStep > SWIPE_LEFT_BACK) {
            sub->animStep = SWIPE_RIGHT_OUT;
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL PokemonStatusSub_AnimSwipeY(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    VecFx32 offset = { 0, 0, 0 };
    s16 sin;

    if (sub->noBounce == FALSE) {
        sin = FX_SinIdx((u16)(sub->animFrame * 0x8000 / 20));
        offset.y = sin * 32 + FX32_CONST(work->happiness >> 6);
        PokemonStatusSub_SetBounce(work, sub, offset.y);
    }
    MultiCellSprite_SetPositionOffset(sub->multiCellSprite[0], &offset);
    sub->animFrame++;
    if (sub->animFrame > 20) {
        sub->animFrame = 0;
        return TRUE;
    }
    return FALSE;
}

static BOOL PokemonStatusSub_AnimCircle(PokemonStatusWork *work, PokemonStatusSubWork *sub, BOOL spinning) {
    static const u16 spinRange = 0x1800;
    VecFx32 offset = { 0, 0, 0 };
    u32 lap;
    u8 i;

    if (sub->noBounce == TRUE) {
        return TRUE;
    }
    if (spinning == TRUE) {
        lap = 0;
        for (i = 0; i < LAP_COUNT; i++) {
            lap += sub->lapFrames[i];
        }
        lap /= LAP_COUNT;
        if (lap < 10) {
            lap = 10;
        }
        if (lap > 20) {
            lap = 20;
        }
        sub->spinTarget = (u16)(20 - lap) * spinRange / 10 + 0x800;
        offset.y += FX_SinIdx(sub->animFrame * 0x222) * 4;
        sub->animFrame++;
        if (sub->animFrame > 120) {
            sub->animFrame = 0;
        }
    } else {
        sub->spinTarget = 0;
    }
    if (sub->spinSpeed < sub->spinTarget) {
        sub->spinSpeed++;
    }
    if (sub->spinSpeed > sub->spinTarget) {
        if (spinning == FALSE) {
            if (sub->spinSpeed >= 32) {
                sub->spinSpeed -= 32;
            } else {
                sub->spinSpeed = 0;
            }
        } else {
            sub->spinSpeed--;
        }
    }
    offset.y += FX32_CONST(sub->spinSpeed) / 16;
    PokemonStatusSub_SetBounce(work, sub, offset.y);
    MultiCellSprite_SetPositionOffset(sub->multiCellSprite[0], &offset);
    MultiCellSprite_PauseAnimation(sub->multiCellSprite[0]);
    if (sub->spinSpeed == 0 && sub->spinTarget == 0) {
        return TRUE;
    }
    return FALSE;
}

static void PokemonStatusSub_HandleTouch(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    TouchRect rects[3] = {
        { 0, 120, 160, 255 },
        { 0, 120, 120, 255 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };
    u32 x;
    u32 y;
    BOOL pressed;
    BOOL held;
    s32 hit;
    u8 i;

    GFL_HIDGetTouchHeldPoint(&x, &y);
    if (work->isEgg) {
        return;
    }
    pressed = GFL_HIDIsTouchPressed();
    held = GFL_HIDIsTouchHeld();
    hit = GFL_HIDGetTouchHeldRect(rects);
    if (sub->state == PSTA_SUB_FRONT) {
        if (hit == 0 || (hit == 1 && pressed == FALSE)) {
            if (pressed == TRUE) {
                sub->isTouching = TRUE;
                sub->gestureDone = FALSE;
                PokemonStatusSub_ResetGesture(&sub->swipeX, x, y);
                PokemonStatusSub_ResetGesture(&sub->swipeY, x, y);
                PokemonStatusSub_ResetGesture(&sub->circle, x, y);
                for (i = 0; i < LAP_COUNT; i++) {
                    sub->lapFrames[i] = 0;
                }
                sub->lapTimer = 0;
                sub->lapIndex = 0;
                sub->circleDirection = PSTA_SUB_CIRCLE_NONE;
            } else if (held == TRUE && sub->isTouching == TRUE) {
                PokemonStatusSub_TrackGestures(work, sub);
            }
            sub->lastTouchX = x;
            sub->lastTouchY = y;
        } else {
            if (sub->isTouching == TRUE && sub->gestureDone == FALSE && sub->anim == PSTA_SUB_ANIM_NONE) {
                sub->state = PSTA_SUB_TURN_TO_BACK;
                sub->turnTimer = 0;
            }
            PokemonStatusSub_ResetGesture(&sub->swipeX, x, y);
            PokemonStatusSub_ResetGesture(&sub->swipeY, x, y);
            PokemonStatusSub_ResetGesture(&sub->circle, x, y);
            sub->isTouching = FALSE;
        }
    } else if (sub->state == PSTA_SUB_BACK) {
        if (hit == 0 || (hit == 1 && pressed == FALSE)) {
            if (pressed == TRUE) {
                sub->isTouching = TRUE;
            }
        } else if (sub->isTouching == TRUE) {
            sub->isTouching = FALSE;
            sub->state = PSTA_SUB_TURN_TO_FRONT;
            sub->turnTimer = 0;
        }
    }
}

static void PokemonStatusSub_HandleMarkings(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    TouchRect rects[7] = {
        { 127, 143, 179, 189 }, { 127, 143, 190, 200 }, { 127, 143, 201, 211 },      { 127, 143, 212, 222 },
        { 127, 143, 223, 233 }, { 127, 143, 234, 244 }, { TOUCH_RECT_END, 0, 0, 0 },
    };
    s32 hit;
    BoxPkm *pkm;
    u32 markings;
    u8 i;
    u8 bit;

    if (work->param->mode == PSTATUS_MODE_LOCK_MARKINGS) {
        return;
    }
    hit = GFL_HIDGetTouchPressedRect(rects);
    if (hit == TOUCH_RECT_NONE) {
        return;
    }
    bit = 1;
    pkm = PokemonStatus_GetBoxPkm(work);
    markings = PML_PkmGetParam(pkm, PKM_PARAM_MARKINGS, NULL);
    markings ^= 1 << hit;
    PML_PkmSetParam(pkm, PKM_PARAM_MARKINGS, markings);
    for (i = 0; i < MARKING_COUNT; i++) {
        if (markings & bit) {
            CellActor_SetSequence(sub->icons[i], i * 2 + 1);
        } else {
            CellActor_SetSequence(sub->icons[i], i * 2);
        }
        bit <<= 1;
    }
}

static void PokemonStatusSub_TrackGestures(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    u32 x;
    u32 y;
    s8 dx;
    s8 dy;
    u32 dir;
    BOOL lap;

    GFL_HIDGetTouchHeldPoint(&x, &y);

    dx = x - sub->swipeX.startX;
    dy = y - sub->swipeX.startY;
    if ((sub->swipeX.dir == PSTA_SUB_DIRECTION_NONE || sub->swipeX.dir == PSTA_SUB_DIRECTION_LEFT) && dx > 16) {
        PokemonStatusSub_AdvanceGesture(&sub->swipeX, x, y, PSTA_SUB_DIRECTION_RIGHT);
    }
    if ((sub->swipeX.dir == PSTA_SUB_DIRECTION_NONE || sub->swipeX.dir == PSTA_SUB_DIRECTION_RIGHT) && dx < -16) {
        PokemonStatusSub_AdvanceGesture(&sub->swipeX, x, y, PSTA_SUB_DIRECTION_LEFT);
    }
    if (dy > 16 || dy < -16 || sub->swipeX.frames > 20) {
        PokemonStatusSub_ResetGesture(&sub->swipeX, x, y);
    }
    sub->swipeX.frames++;

    dx = x - sub->swipeY.startX;
    dy = y - sub->swipeY.startY;
    if ((sub->swipeY.dir == PSTA_SUB_DIRECTION_NONE || sub->swipeY.dir == PSTA_SUB_DIRECTION_UP) && dy > 16) {
        PokemonStatusSub_AdvanceGesture(&sub->swipeY, x, y, PSTA_SUB_DIRECTION_DOWN);
    }
    if ((sub->swipeY.dir == PSTA_SUB_DIRECTION_NONE || sub->swipeY.dir == PSTA_SUB_DIRECTION_DOWN) && dy < -16) {
        PokemonStatusSub_AdvanceGesture(&sub->swipeY, x, y, PSTA_SUB_DIRECTION_UP);
    }
    if (dx > 16 || dx < -16 || sub->swipeY.frames > 20) {
        PokemonStatusSub_ResetGesture(&sub->swipeY, x, y);
    }
    sub->swipeY.frames++;

    dx = x - sub->circle.startX;
    dy = y - sub->circle.startY;
    dir = PSTA_SUB_DIRECTION_NONE;
    lap = FALSE;
    if (dx > 16) {
        dir = PSTA_SUB_DIRECTION_RIGHT;
    } else if (dx < -16) {
        dir = PSTA_SUB_DIRECTION_LEFT;
    } else if (dy > 16) {
        dir = PSTA_SUB_DIRECTION_DOWN;
    } else if (dy < -16) {
        dir = PSTA_SUB_DIRECTION_UP;
    }
    if (dir != PSTA_SUB_DIRECTION_NONE && dir != sub->circle.dir) {
        if (sub->circle.dir + 1 == dir ||
            (sub->circle.dir == PSTA_SUB_DIRECTION_UP && dir == PSTA_SUB_DIRECTION_RIGHT)) {
            if (sub->circleDirection == PSTA_SUB_CIRCLE_NONE || sub->circleDirection == PSTA_SUB_CIRCLE_CLOCKWISE) {
                sub->circleDirection = PSTA_SUB_CIRCLE_CLOCKWISE;
                PokemonStatusSub_AdvanceGesture(&sub->circle, x, y, dir);
                if (sub->circle.dir == PSTA_SUB_DIRECTION_UP) {
                    lap = TRUE;
                }
            } else {
                sub->circleDirection = PSTA_SUB_CIRCLE_NONE;
                PokemonStatusSub_ResetGesture(&sub->circle, x, y);
            }
        } else if (sub->circle.dir - 1 == dir ||
                   (sub->circle.dir == PSTA_SUB_DIRECTION_RIGHT && dir == PSTA_SUB_DIRECTION_UP)) {
            if (sub->circleDirection == PSTA_SUB_CIRCLE_COUNTERCLOCKWISE ||
                sub->circleDirection == PSTA_SUB_CIRCLE_NONE) {
                sub->circleDirection = PSTA_SUB_CIRCLE_COUNTERCLOCKWISE;
                PokemonStatusSub_AdvanceGesture(&sub->circle, x, y, dir);
                if (sub->circle.dir == PSTA_SUB_DIRECTION_UP) {
                    lap = TRUE;
                }
            } else {
                sub->circleDirection = PSTA_SUB_CIRCLE_NONE;
                PokemonStatusSub_ResetGesture(&sub->circle, x, y);
            }
        } else if (sub->circle.dir == PSTA_SUB_DIRECTION_NONE) {
            sub->circle.dir = dir;
        }
    }
    if (sub->circle.frames > 20) {
        sub->circleDirection = PSTA_SUB_CIRCLE_NONE;
        PokemonStatusSub_ResetGesture(&sub->circle, x, y);
    }
    PokemonStatusSub_CountLap(work, sub, lap);
    sub->circle.frames++;
}

static void PokemonStatusSub_ResetGesture(PokemonStatusSubGesture *gesture, u32 x, u32 y) {
    gesture->count = 0;
    gesture->dir = PSTA_SUB_DIRECTION_NONE;
    gesture->frames = 0;
    gesture->startX = x;
    gesture->startY = y;
}

static void PokemonStatusSub_AdvanceGesture(PokemonStatusSubGesture *gesture, u32 x, u32 y, u32 dir) {
    gesture->count++;
    gesture->dir = dir;
    gesture->frames = 0;
    gesture->startX = x;
    gesture->startY = y;
}

static void PokemonStatusSub_CountLap(PokemonStatusWork *work, PokemonStatusSubWork *sub, BOOL lap) {
    if (lap == TRUE) {
        sub->lapFrames[sub->lapIndex] = sub->lapTimer;
        sub->lapTimer = 0;
        sub->lapIndex++;
        if (sub->lapIndex >= LAP_COUNT) {
            sub->lapIndex = 0;
        }
    }
    sub->lapTimer++;
}

static void PokemonStatusSub_CreateSprites(PokemonStatusWork *work, PokemonStatusSubWork *sub, BoxPkm *boxPkm) {
    VecFx32 size = { FX32_CONST(16), FX32_CONST(16), FX32_ONE };
    VecFx32 scale = { FX32_ONE, FX32_CONST(2.2), FX32_ONE };
    VecFx32 backScale = { FX32_CONST(1.8), FX32_CONST(2.5), FX32_ONE };
    VecFx32 pos = { FX32_CONST(4.7), 0, FX32_CONST(-32) };
    PartyPkm *pkm = PokemonStatus_GetPartyPkm(work);

    PokemonStatusSub_AdjustForSpecies(work, sub, &size, &scale);
    sub->multiCellSprite[0] =
        MultiCellSpriteSystem_AddPartyPkm(work->multiCellSpriteSystem, pkm, 0, FX32_CONST(216), FX32_CONST(72), 0);
    MultiCellSprite_SetShadowAlpha(sub->multiCellSprite[0], 2);
    MultiCellSprite_SetShadowRotX(sub->multiCellSprite[0], DEG_TO_IDX(300));
    MultiCellSprite_SetShadowScale(sub->multiCellSprite[0], &scale);
    MultiCellSprite_SetLoopAnimation(sub->multiCellSprite[0]);
    MultiCellSprite_SetScaleOffset(sub->multiCellSprite[0], &size);
    sub->multiCellSprite[1] =
        MultiCellSpriteSystem_AddPartyPkm(work->multiCellSpriteSystem, pkm, 1, FX32_CONST(216), FX32_CONST(72), 0);
    MultiCellSprite_SetShadowAlpha(sub->multiCellSprite[1], 2);
    MultiCellSprite_SetShadowRotX(sub->multiCellSprite[1], DEG_TO_IDX(300));
    MultiCellSprite_SetShadowScale(sub->multiCellSprite[1], &backScale);
    MultiCellSprite_SetLoopAnimation(sub->multiCellSprite[1]);
    MultiCellSprite_SetScaleOffset(sub->multiCellSprite[1], &size);
    PokemonStatusSub_SetBounce(work, sub, 0);
    PokemonStatusSub_SetSpritePosition(work, sub, &pos);
    if (sub->frontShown == TRUE) {
        MultiCellSprite_Show(sub->multiCellSprite[0]);
        MultiCellSprite_Hide(sub->multiCellSprite[1]);
    } else {
        MultiCellSprite_Show(sub->multiCellSprite[1]);
        MultiCellSprite_Hide(sub->multiCellSprite[0]);
    }
}

static void PokemonStatusSub_RemoveSprites(PokemonStatusWork *work, PokemonStatusSubWork *sub) {
    MultiCellSprite_Hide(sub->multiCellSprite[0]);
    MultiCellSprite_Hide(sub->multiCellSprite[1]);
    MultiCellSpriteSystem_Remove(work->multiCellSpriteSystem, sub->multiCellSprite[0]);
    MultiCellSpriteSystem_Remove(work->multiCellSpriteSystem, sub->multiCellSprite[1]);
    sub->multiCellSprite[0] = NULL;
    sub->multiCellSprite[1] = NULL;
}

static void PokemonStatusSub_SetBounce(PokemonStatusWork *work, PokemonStatusSubWork *sub, fx32 bounce) {
    VecFx32 pos = { FX32_CONST(4.7), 0, FX32_CONST(-32) };

    sub->bounceOffset.x = FX_Mul(FX_SinIdx(DEG_TO_IDX(300)), bounce);
    sub->bounceOffset.y = FX_Mul(FX_CosIdx(DEG_TO_IDX(300)), bounce);
    sub->bounceOffset.z = 0;
    PokemonStatusSub_SetSpritePosition(work, sub, &pos);
}

static void PokemonStatusSub_SetSpritePosition(PokemonStatusWork *work, PokemonStatusSubWork *sub, const VecFx32 *pos) {
    VecFx32 sum;

    VEC_Add(pos, &sub->bounceOffset, &sum);
    MultiCellSprite_SetShadowOffset(sub->multiCellSprite[0], &sum);
    MultiCellSprite_SetShadowOffset(sub->multiCellSprite[1], &sum);
}

static void PokemonStatusSub_AdjustForSpecies(PokemonStatusWork *work, PokemonStatusSubWork *sub, VecFx32 *size,
                                              VecFx32 *scale) {
    u32 species = PML_PkmGetParam(PokemonStatus_GetBoxPkm(work), PKM_PARAM_SPECIES, NULL);

    if (species == SPECIES_CHARMELEON) {
        scale->y = FX32_CONST(2.6);
        size->y = FX32_CONST(15.3);
    } else if (species == SPECIES_VULPIX) {
        size->y = FX32_CONST(15.7);
    } else if (species == SPECIES_SEEL) {
        size->y = size->x = FX32_CONST(16.4);
    } else if (species == SPECIES_CYNDAQUIL) {
        size->x = FX32_CONST(15.9);
        size->y = FX32_CONST(15.7);
    } else if (species == SPECIES_MAREEP) {
        size->y = size->x = FX32_CONST(16.2);
    } else if (species == SPECIES_DELIBIRD) {
        size->y = size->x = FX32_CONST(15.8);
    } else if (species == SPECIES_TYRANITAR) {
        size->y = size->x = FX32_CONST(15.8);
    } else if (species == SPECIES_MANECTRIC) {
        size->y = size->x = FX32_CONST(15.5);
    } else if (species == SPECIES_PLUSLE) {
        size->y = size->x = FX32_CONST(15.7);
    } else if (species == SPECIES_MONFERNO) {
        size->x = FX32_CONST(15.7);
        size->y = FX32_CONST(15.6);
    }
}
