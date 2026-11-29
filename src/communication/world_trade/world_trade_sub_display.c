// The ROM names this file worldtrade_sublcd.c.
#include "types.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "system/sound/sound_system.h"

// Steps of WorldTrade_HeroDemo.
enum {
    HERO_ENTER_WALK_TO_STOP = 0,
    HERO_ENTER_WAIT_ANIMATION = 1,
    HERO_ENTER_WALK_TO_END = 2,
    HERO_ENTER_FINISH = 3,
};

// Steps of WorldTrade_ReturnHeroDemo.
enum {
    HERO_RETURN_WALK_TO_STOP = 0,
    HERO_RETURN_WAIT_ANIMATION = 1,
    HERO_RETURN_WALK_OUT = 2,
    HERO_RETURN_FINISH = 3,
};

// The Global Trade Station's lower screen, the trade room: the player, who walks in and out, and the people that
// stand for the trainers a search found. The names are ours, guessed

// The player's walk into or out of the trade room
typedef struct {
    int seq;
    int y;
    WorldTradeWork *work;
} SubLcdHeroDemo;

static void SubLcd_HeroAnimSet(SubLcdHeroDemo *demo, int seq);
static void SubLcd_HeroDemoTask(TCB *tcb, void *data);
static void SubLcd_ReturnHeroDemoTask(TCB *tcb, void *data);
static void SubLcd_ActorPosition(CellActor *actor, int x, int y);
static int SubLcd_ObjAnimBase(int index);
static void SubLcd_FieldObjLoad(WorldTradeWork *work);
static void SubLcd_FieldObjTrans(NNSG2dCharacterData **charData, NNSG2dPaletteData *pltt, int index, int trainerType,
                                 int gender);

// Where the characters of each person go in OBJ VRAM
static const u16 sFieldObjCharOffsets[7] = { 0x200, 0x400, 0x600, 0x800, 0xa00, 0xc00, 0xe00 };

// The palette of each trainer type's person
static const u8 sFieldObjPalettes[16] = { 2, 3, 6, 5, 4, 5, 2, 0, 1, 3, 6, 5, 4, 7, 7, 0 };

// Where the people stand
static const struct {
    u16 x;
    u16 y;
} sSubLcdObjPosition[7] = {
    { 128, 50 }, { 96, 51 }, { 160, 51 }, { 64, 66 }, { 192, 66 }, { 48, 98 }, { 208, 98 },
};

static const TouchRect sSubLcdObjTouchRects[] = {
    { 58, 90, 112, 144 },  { 59, 91, 80, 112 },  { 59, 91, 144, 176 },   { 74, 106, 48, 80 },
    { 74, 106, 176, 208 }, { 106, 138, 32, 64 }, { 106, 138, 192, 224 }, { TOUCH_RECT_END, 0, 0, 0 },
};

void WorldTrade_SubLcdActorAdd(WorldTradeWork *work) {
    CellActorSetup setup;
    CellActorPosition pos;
    int i;

    SubLcd_FieldObjLoad(work);

    setup.x = 128;
    setup.y = 130;
    setup.sequence = 0;
    setup.priority = 0;
    setup.bgPriority = 0;
    work->subActor[0] = CellActor_Create(
        work->cellActorUnit, work->cellActorResource[WT_CELL_ACTOR_RESOURCE_HERO][WT_CELL_ACTOR_RESOURCE_CHAR],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_HERO][WT_CELL_ACTOR_RESOURCE_PLTT],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_HERO][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 1,
        HEAPID_WORLD_TRADE);
    CellActor_SetAutoAnim(work->subActor[0], TRUE);
    CellActor_SetBgPriority(work->subActor[0], 2);
    CellActor_SetSequence(work->subActor[0], 3);
    CellActor_SetVisible(work->subActor[0], TRUE);

    for (i = 0; i < 7; i++) {
        work->subActor[1 + i] = CellActor_Create(
            work->cellActorUnit, work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_CHAR],
            work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_PLTT],
            work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 1,
            HEAPID_WORLD_TRADE);
        CellActor_SetAutoAnim(work->subActor[1 + i], TRUE);
        CellActor_SetSequence(work->subActor[1 + i], i * 4 + 14);
        CellActor_SetVisible(work->subActor[1 + i], FALSE);
        SubLcd_ActorPosition(work->subActor[1 + i], sSubLcdObjPosition[i].x, sSubLcdObjPosition[i].y);
        CellActor_SetBgPriority(work->subActor[1 + i], 2);
        CellActor_SetPalette(work->subActor[1 + i], (u8)(i + 2), 1);
    }

    work->partnerCursorActor = CellActor_Create(
        work->cellActorUnit, work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_CHAR],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_PLTT],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 1,
        HEAPID_WORLD_TRADE);
    CellActor_SetAutoAnim(work->partnerCursorActor, TRUE);
    CellActor_SetSequence(work->partnerCursorActor, 43);
    CellActor_SetVisible(work->partnerCursorActor, FALSE);
    SubLcd_ActorPosition(work->partnerCursorActor, 128, 82);
    CellActor_SetBgPriority(work->partnerCursorActor, 1);

    work->promptDsActor = CellActor_Create(
        work->cellActorUnit, work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_CHAR],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_PLTT],
        work->cellActorResource[WT_CELL_ACTOR_RESOURCE_SUB][WT_CELL_ACTOR_RESOURCE_CELL], &setup, 1,
        HEAPID_WORLD_TRADE);
    CellActor_SetAutoAnim(work->promptDsActor, TRUE);
    CellActor_SetSequence(work->promptDsActor, 42);
    WorldTrade_ActorPosition(work->promptDsActor, 55, work->drawOffset + 168);
    CellActor_SetVisible(work->promptDsActor, FALSE);

    for (i = 0; i < 8; i++) {
        CellActor_GetSurfacePosition(work->subActor[i], &pos, 1);
        work->subActorY[i][0] = pos.x;
        work->subActorY[i][1] = pos.y;
    }
}

void WorldTrade_HeroDemo(WorldTradeWork *work) {
    SubLcdHeroDemo *demo;

    WorldTrade_SubLcdActorAdd(work);
    work->heroDemoWork =
        GFL_HeapAllocate(HEAPID_WORLD_TRADE, sizeof(SubLcdHeroDemo), FALSE, "worldtrade_sublcd.c", 212);
    work->demoTask = GFL_TCBManagerAddTask(work->tcbManager, SubLcd_HeroDemoTask, work->heroDemoWork, 5);
    demo = GFL_TCBGetData(work->demoTask);
    demo->seq = HERO_ENTER_WALK_TO_STOP;
    demo->y = -40;
    demo->work = work;
    work->demoEnd = 0;
    SubLcd_HeroAnimSet(demo, 0);
    GFL_SoundSEPlay(SEQ_SE_SYS_86);
}

static void SubLcd_HeroAnimSet(SubLcdHeroDemo *demo, int seq) {
    CellActor_SetSequence(demo->work->subActor[0], seq);
}

static void SubLcd_HeroDemoTask(TCB *tcb, void *data) {
    SubLcdHeroDemo *demo = data;
    WorldTradeWork *work = demo->work;

    switch (demo->seq) {
    case HERO_ENTER_WALK_TO_STOP:
        if (demo->y > 160) {
            demo->y = 160;
            demo->seq = HERO_ENTER_WAIT_ANIMATION;
            SubLcd_HeroAnimSet(demo, 1);
        }
        demo->y += 2;
        SubLcd_ActorPosition(work->subActor[0], 128, demo->y);
        break;
    case HERO_ENTER_WAIT_ANIMATION:
        if (!CellActor_IsAnimActive(work->subActor[0])) {
            SubLcd_HeroAnimSet(demo, 2);
            demo->seq = HERO_ENTER_WALK_TO_END;
        }
        break;
    case HERO_ENTER_WALK_TO_END:
        if (demo->y <= 138) {
            demo->y = 138;
            demo->seq = HERO_ENTER_FINISH;
            SubLcd_HeroAnimSet(demo, 3);
        } else {
            demo->y--;
        }
        SubLcd_ActorPosition(work->subActor[0], 128, demo->y);
        break;
    case HERO_ENTER_FINISH:
        GFL_SoundSEPlay(SEQ_SE_PC_LOGIN);
        demo->work->demoEnd = 1;
        GFL_HeapFree(demo);
        GFL_TCBRemove(tcb);
        break;
    }
}

void WorldTrade_ReturnHeroDemo(WorldTradeWork *work) {
    SubLcdHeroDemo *demo;

    work->heroDemoWork =
        GFL_HeapAllocate(HEAPID_WORLD_TRADE, sizeof(SubLcdHeroDemo), FALSE, "worldtrade_sublcd.c", 336);
    work->demoTask = GFL_TCBManagerAddTask(work->tcbManager, SubLcd_ReturnHeroDemoTask, work->heroDemoWork, 5);
    demo = GFL_TCBGetData(work->demoTask);
    demo->seq = HERO_RETURN_WALK_TO_STOP;
    demo->y = 138;
    demo->work = work;
    SubLcd_HeroAnimSet(demo, 5);
    GFL_SoundSEPlay(SEQ_SE_PC_LOGOFF);
}

static void SubLcd_ReturnHeroDemoTask(TCB *tcb, void *data) {
    SubLcdHeroDemo *demo = data;
    WorldTradeWork *work = demo->work;

    switch (demo->seq) {
    case HERO_RETURN_WALK_TO_STOP:
        if (demo->y > 160) {
            demo->y = 160;
            demo->seq = HERO_RETURN_WAIT_ANIMATION;
            SubLcd_HeroAnimSet(demo, 6);
        }
        demo->y += 1;
        SubLcd_ActorPosition(work->subActor[0], 128, demo->y);
        break;
    case HERO_RETURN_WAIT_ANIMATION:
        if (!CellActor_IsAnimActive(work->subActor[0])) {
            SubLcd_HeroAnimSet(demo, 0);
            demo->seq = HERO_RETURN_WALK_OUT;
            GFL_SoundSEPlay(SEQ_SE_SYS_87);
        }
        break;
    case HERO_RETURN_WALK_OUT:
        if (demo->y < -20) {
            demo->seq = HERO_RETURN_FINISH;
            SubLcd_HeroAnimSet(demo, 3);
        }
        demo->y -= 2;
        SubLcd_ActorPosition(work->subActor[0], 128, demo->y);
        break;
    case HERO_RETURN_FINISH:
        work->demoEnd = 1;
        GFL_HeapFree(demo);
        GFL_TCBRemove(tcb);
        break;
    }
}

static void SubLcd_ActorPosition(CellActor *actor, int x, int y) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y - 8;
    CellActor_SetSurfacePosition(actor, &pos, 1);
}

int WorldTrade_SubLcdObjHitCheck(int count) {
    int ret = GFL_HIDGetTouchPressedRect(sSubLcdObjTouchRects);

    if (ret == TOUCH_RECT_NONE || ret >= count) {
        ret = TOUCH_RECT_NONE;
    }
    return ret;
}

void WorldTrade_SubLcdMatchObjAppear(WorldTradeWork *work, int count, int appear) {
    int i;

    if (count != 0 && appear == 1) {
        GFL_SoundSEPlay(SEQ_SE_FLD_05);
    }
    for (i = 0; i < 7; i++) {
        if (i < count) {
            SubLcd_FieldObjTrans(work->fieldObjCharacterData, work->fieldObjPaletteData, i,
                                 work->downloadPokemonData[i].trainerType, work->downloadPokemonData[i].gender);
            if (appear) {
                CellActor_SetSequence(work->subActor[1 + i], i * 4 + 14);
            } else {
                CellActor_SetSequence(work->subActor[1 + i], i * 4 + 17);
            }
            CellActor_SetVisible(work->subActor[1 + i], TRUE);
        } else {
            CellActor_SetVisible(work->subActor[1 + i], FALSE);
        }
    }
}

static int SubLcd_ObjAnimBase(int index) {
    return index * 4 + 14;
}

void WorldTrade_SubLcdMatchObjHide(WorldTradeWork *work) {
    int i;

    for (i = 0; i < 7; i++) {
        if (work->subActor[1 + i] != NULL) {
            if (CellActor_GetSequence(work->subActor[1 + i]) != SubLcd_ObjAnimBase(i) + 1 &&
                CellActor_IsVisible(work->subActor[1 + i])) {
                CellActor_SetSequence(work->subActor[1 + i], SubLcd_ObjAnimBase(i) + 1);
            }
        }
    }
}

static void SubLcd_FieldObjLoad(WorldTradeWork *work) {
    int i;

    work->fieldObjPaletteBuf =
        GFL_G2DIOReadNCLR(ARCID_WIFI_UNIONCHAR, 0, &work->fieldObjPaletteData, HEAPID_WORLD_TRADE);
    for (i = 0; i < 16; i++) {
        work->fieldObjCharacterBuf[i] = GFL_G2DIOReadOBJNCGR(ARCID_WIFI_UNIONCHAR, 0x31 + i, FALSE,
                                                             &work->fieldObjCharacterData[i], HEAPID_WORLD_TRADE);
    }
    for (i = 0; i < 16; i++) {
        DC_FlushRange(work->fieldObjCharacterData[i]->pRawData, 0x200);
    }
}

static void SubLcd_FieldObjTrans(NNSG2dCharacterData **charData, NNSG2dPaletteData *pltt, int index, int trainerType,
                                 int gender) {
    u8 *palette;

    if (trainerType > 16) {
        trainerType = 16;
    } else if (trainerType < 0) {
        trainerType = 0;
    }
    palette = pltt->pRawData;
    GXS_LoadOBJ(charData[trainerType]->pRawData, sFieldObjCharOffsets[index], 0x200);
    GXS_LoadOBJPltt(palette + sFieldObjPalettes[trainerType] * 32, (index + 2) * 32, 32);
}

void WorldTrade_FreeFieldObjData(WorldTradeWork *work) {
    int i;

    if (work->demoEnd) {
        if (work->fieldObjPaletteBuf != NULL) {
            GFL_HeapFree(work->fieldObjPaletteBuf);
            work->fieldObjPaletteBuf = NULL;
        }
        for (i = 0; i < 16; i++) {
            if (work->fieldObjCharacterBuf[i] != NULL) {
                GFL_HeapFree(work->fieldObjCharacterBuf[i]);
                work->fieldObjCharacterBuf[i] = NULL;
            }
        }
    }
}

void WorldTrade_SetPartnerCursorPosition(WorldTradeWork *work, int index, int offsetY) {
    SubLcd_ActorPosition(work->partnerCursorActor, sSubLcdObjPosition[index].x,
                         offsetY + (sSubLcdObjPosition[index].y + 32));
}

void WorldTrade_SetPartnerExchangePosition(WorldTradeWork *work) {
    int i;

    for (i = 0; i < 8; i++) {
        if (work->subActor[i] != NULL) {
            WorldTrade_ActorPosition(work->subActor[i], work->subActorY[i][0], work->subActorY[i][1]);
        }
    }
}

void WorldTrade_SetPartnerExchangePositionIsReturns(WorldTradeWork *work) {
    int i;

    for (i = 0; i < 8; i++) {
        if (work->subActor[i] != NULL) {
            WorldTrade_ActorPosition(work->subActor[i], work->subActorY[i][0], work->subActorY[i][1] + 32);
        }
    }
}
