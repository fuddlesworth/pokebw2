// The ROM names this file pokemontrade_demo_down.c.
#include "types.h"
#include "communication/pokemon_trade/pokemon_trade_local.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "pml/pml_multi_cell_sprite.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_wipe.h"

// pokemontrade_demo_down.c, a guessed name: one of the trade demo's three scenes, a copy of the template that
// pokemontrade_demo_common.c and pokemontrade_demo_up.c share, whose sprites fly by in front of the effects

// The scene's frame counter starts at this frame
#define DOWN_START_FRAME 0x2b5

static int PokemonTradeDemoDown_Frame(int frame);
static void PokemonTradeDemoDown_InitSide(PokemonTradeWork *work, u8 *ownedByPlayer, u8 *noBounce, PlayerInfo *player,
                                          BOOL partner);
static void PokemonTradeDemoDown_CreateActor(PokemonTradeWork *work);
static void PokemonTradeDemoDown_LoadResources(PokemonTradeWork *work);
static void PokemonTradeDemoDown_FreeSprite(PokemonTradeWork *work);
static void PokemonTradeDemoDown_SetTimer(PokemonTradeWork *work, int timer);
static void PokemonTradeDemoDown_StartBgmTimer(PokemonTradeWork *work);
static void PokemonTradeDemoDown_End(PokemonTradeWork *work);
static void PokemonTradeDemoDown_FreeMove(PokemonTradeWork *work, int index);
static void PokemonTradeDemoDown_StartMove(PokemonTradeWork *work, int index);
static void PokemonTradeDemoDown_ShowSprite(PokemonTradeWork *work, int index);
static void PokemonTradeDemoDown_FollowEmitterPath0(SPLEmitter *emitter, u32 type);
static void PokemonTradeDemoDown_AttachEmitterPath0(SPLEmitter *emitter);
static void PokemonTradeDemoDown_FollowEmitterPath1(SPLEmitter *emitter, u32 type);
static void PokemonTradeDemoDown_AttachEmitterPath1(SPLEmitter *emitter);
static void PokemonTradeDemoDown_Init(PokemonTradeWork *work);
static void PokemonTradeDemoDown_Wait1(PokemonTradeWork *work);
static void PokemonTradeDemoDown_Wait2(PokemonTradeWork *work);
static void PokemonTradeDemoDown_Run(PokemonTradeWork *work);

// The hops of a Pokémon's sprite, as offsets from its place: one hop of 18 frames, or two of 40. The common file has
// the same
// clang-format off
static VecFx32 sTradeDemoDownHopPath[18] = {
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0x3e1d, 0 },
    { 0, 0x7800, 0 },
    { 0, 0xa9b4, 0 },
    { 0, 0xcfd8, 0 },
    { 0, 0xe7d2, 0 },
    { 0, 0xf000, 0 },
    { 0, 0xe7d2, 0 },
    { 0, 0xcfd8, 0 },
    { 0, 0xa9b4, 0 },
    { 0, 0x7800, 0 },
    { 0, 0x3e1d, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
};

// clang-format on

static VecFx32 sTradeDemoDownLongHopPath[40] = {
    { 0, 0, 0 },      { 0, 0x2969, 0 }, { 0, 0x5000, 0 }, { 0, 0x7123, 0 }, { 0, 0x8a90, 0 }, { 0, 0x9a8c, 0 },
    { 0, 0xa000, 0 }, { 0, 0x9a8c, 0 }, { 0, 0x8a90, 0 }, { 0, 0x7123, 0 }, { 0, 0x5000, 0 }, { 0, 0x2969, 0 },
    { 0, 0, 0 },      { 0, 0, 0 },      { 0, 0x2969, 0 }, { 0, 0x5000, 0 }, { 0, 0x7123, 0 }, { 0, 0x8a90, 0 },
    { 0, 0x9a8c, 0 }, { 0, 0xa000, 0 }, { 0, 0x9a8c, 0 }, { 0, 0x8a90, 0 }, { 0, 0x7123, 0 }, { 0, 0x5000, 0 },
    { 0, 0x2969, 0 }, { 0, 0, 0 },      { 0, 0, 0 },      { 0, 0x2969, 0 }, { 0, 0x5000, 0 }, { 0, 0x7123, 0 },
    { 0, 0x8a90, 0 }, { 0, 0x9a8c, 0 }, { 0, 0xa000, 0 }, { 0, 0x9a8c, 0 }, { 0, 0x8a90, 0 }, { 0, 0x7123, 0 },
    { 0, 0x5000, 0 }, { 0, 0x2969, 0 }, { 0, 0, 0 },      { 0, 0, 0 },
};

// The path that the sprites follow when they don't hop, which nothing fills
static VecFx32 sTradeDemoDownScenePath[20];

// Whether the Pokémon of a side belongs to a trainer, and whether it is an egg or doesn't bounce
static void PokemonTradeDemoDown_InitSide(PokemonTradeWork *work, u8 *ownedByPlayer, u8 *noBounce, PlayerInfo *player,
                                          BOOL partner) {
    PartyPkm *pkm;
    int side;
    u32 egg;
    u32 species;
    u32 form;
    u32 noBounceParam;
    PersonalData *personal;

    if (partner) {
        if (PokemonTrade_IsNegotiationType(work)) {
            side = 1;
        } else {
            side = 0;
        }
    } else {
        if (PokemonTrade_IsNegotiationType(work)) {
            side = 0;
        } else {
            side = 1;
        }
    }
    pkm = PokemonTrade_GetPkm(work, side);
    PokemonParty_GetParam(pkm, PKM_PARAM_ID, NULL);
    species = PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
    form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    egg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    if (egg == 0) {
        personal = PML_PersonalLoad(species, form, work->heapId);
        noBounceParam = PML_PersonalGetParam(personal, PERSONAL_NO_BOUNCE);
        PML_PersonalFree(personal);
    }
    if (egg != 0) {
        *noBounce = TRUE;
    } else if (noBounceParam != 0) {
        *noBounce = TRUE;
    } else {
        *noBounce = FALSE;
    }
    if (!IsTrainerOT(pkm, player)) {
        *ownedByPlayer = FALSE;
    } else {
        *ownedByPlayer = TRUE;
    }
}

// Creates the effects' sprite, or restarts it
static void PokemonTradeDemoDown_CreateActor(PokemonTradeWork *work) {
    if (work->work3D->actor == NULL) {
        CellActorSetup setup;

        setup.x = 128;
        setup.y = 99;
        setup.sequence = 0;
        setup.priority = 0;
        setup.bgPriority = 0;
        work->work3D->actor = CellActor_Create(work->cellActorUnit, work->objResource[TRADE_OBJRES_CHAR_DEMO],
                                               work->objResource[TRADE_OBJRES_PLTT_DEMO],
                                               work->objResource[TRADE_OBJRES_CELL_DEMO], &setup, 0, work->heapId);
        CellActor_SetAutoAnim(work->work3D->actor, TRUE);
        CellActor_SetVisible(work->work3D->actor, TRUE);
    } else {
        CellActor_RestartAnim(work->work3D->actor);
    }
}

// Loads the sprite's resources
static void PokemonTradeDemoDown_LoadResources(PokemonTradeWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_POKEMONTRADE_DEMO, work->heapId);

    work->objResource[TRADE_OBJRES_CHAR_DEMO] = CellActorSystem_LoadChars(arc, 2, FALSE, 0, work->heapId);
    work->objResource[TRADE_OBJRES_PLTT_DEMO] = CellActorSystem_LoadPlttRange(arc, 3, 0, 0xe0, 0, 1, work->heapId);
    work->objResource[TRADE_OBJRES_CELL_DEMO] = CellActorSystem_LoadCellAnims(arc, 1, 0, work->heapId);
    GFL_ArcToolFree(arc);
    work->work3D->actor = NULL;
}

static void PokemonTradeDemoDown_FreeSprite(PokemonTradeWork *work) {
    if (work->work3D->actor != NULL) {
        CellActor_Delete(work->work3D->actor);
    }
    if (work->objResource[TRADE_OBJRES_CHAR_DEMO] != 0) {
        CellActorSystem_FreeChars(work->objResource[TRADE_OBJRES_CHAR_DEMO]);
        CellActorSystem_FreePltt(work->objResource[TRADE_OBJRES_PLTT_DEMO]);
        CellActorSystem_FreeCellAnims(work->objResource[TRADE_OBJRES_CELL_DEMO]);
    }
    work->objResource[TRADE_OBJRES_CHAR_DEMO] = 0;
    work->objResource[TRADE_OBJRES_PLTT_DEMO] = 0;
    work->objResource[TRADE_OBJRES_CELL_DEMO] = 0;
    work->work3D->actor = NULL;
}

// Does nothing and returns its argument. The frame that a step happens at goes through it
static int PokemonTradeDemoDown_Frame(int frame) {
    return frame;
}

static void PokemonTradeDemoDown_SetTimer(PokemonTradeWork *work, int timer) {
    work->timer = timer;
}

static void PokemonTradeDemoDown_StartBgmTimer(PokemonTradeWork *work) {
    work->bgmTimer = 1;
}

// Frees the effects and goes on to the save
static void PokemonTradeDemoDown_End(PokemonTradeWork *work) {
    PokemonTradeDemoDown_FreeSprite(work);
    PokemonTrade3D_ExitParticleManager(work->work3D, 6);
    PokemonTrade3D_FreeParticleResources(work->work3D);
    GFL_HeapFree(work->work3D);
    work->work3D = NULL;
    PokemonTrade_SetState(work, PokemonTradeSave_ResetCellActorAndBeginEvent);
}

static void PokemonTradeDemoDown_FreeMove(PokemonTradeWork *work, int index) {
    // BUG: frees the first move whatever the index, so the second call of the scene does nothing
#ifdef BUGFIX
    if (work->multiCellSpriteMoves[index] != NULL) {
        GFL_HeapFree(work->multiCellSpriteMoves[index]);
        work->multiCellSpriteMoves[index] = NULL;
    }
#else
    if (work->multiCellSpriteMoves[0] != NULL) {
        GFL_HeapFree(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = NULL;
    }
#endif
}

// Plays the voice of the other machine's Pokémon and makes a sprite hop or bounce where it is
static void PokemonTradeDemoDown_StartMove(PokemonTradeWork *work, int index) {
    PartyPkm *pkm;
    VecFx32 pos;

    pkm = PokemonTrade_GetPkm(work, 1 - PokemonTrade_IsNegotiationType(work));
    PokemonParty_GetParam(pkm, PKM_PARAM_ID, NULL);
    if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0) {
        u32 species = PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
        u32 form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
        PokemonVoice_Play(species, form, 0x40, 0, 0, 0, 0, NULL);
    }
    if (work->recvPkmReturns == 0) {
        MultiCellSprite_GetPosition(work->multiCellSprite[index], &pos);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[3]);
        if (work->recvPkmNoBounce[0] != 0) {
            work->multiCellSpriteMoves[3] = TradeMultiCellSpriteMove_CreateWithPath(
                work->multiCellSprite[index], 20, &pos, sTradeDemoDownScenePath, work->heapId);
        } else {
            work->multiCellSpriteMoves[3] = TradeMultiCellSpriteMove_CreateWithPath(
                work->multiCellSprite[index], 40, &pos, sTradeDemoDownLongHopPath, work->heapId);
        }
    } else {
        u32 pair[4] = { 2, 3, 0, 1 };
        MULTI_CELL_SPRITE *target = work->multiCellSprite[pair[index]];

        MultiCellSprite_GetPosition(work->multiCellSprite[index], &pos);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[3]);
        if (work->recvPkmNoBounce[0] != 0) {
            work->multiCellSpriteMoves[3] =
                TradeMultiCellSpriteMove_CreateWithPath(target, 20, &pos, sTradeDemoDownScenePath, work->heapId);
        } else {
            work->multiCellSpriteMoves[3] =
                TradeMultiCellSpriteMove_CreateWithPath(target, 18, &pos, sTradeDemoDownHopPath, work->heapId);
        }
    }
}

// Shows a sprite still, at the start of the scene, and scales it by its size
static void PokemonTradeDemoDown_ShowSprite(PokemonTradeWork *work, int index) {
    VecFx32 pos;

    MultiCellSprite_Show(work->multiCellSprite[index]);
    pos.x = 0;
    pos.y = FX32_CONST(-23);
    pos.z = FX32_CONST(10);
    MultiCellSprite_SetPosition(work->multiCellSprite[index], &pos);
    MultiCellSprite_PauseAnimation(work->multiCellSprite[index]);
    MultiCellSprite_GetScale(work->multiCellSprite[index], &pos);
    if (pos.x < 0) {
        pos.x = -FX32_ONE * 16;
    } else {
        pos.x = FX32_ONE * 16;
    }
    pos.y = FX32_ONE * 16;
    pos.z = FX32_ONE;
    MultiCellSprite_SetScale(work->multiCellSprite[index], &pos);
}

// The emitter follows the first path of the 3D effects
static void PokemonTradeDemoDown_FollowEmitterPath0(SPLEmitter *emitter, u32 type) {
    if (type != 0 && emitter != NULL) {
        PokemonTradeWork *work = ParticleEmitter_GetUserData(emitter);

        if (work->work3D->emitterPaths[0] != NULL) {
            VecFx32 pos = { 0, 0, 0 };

            GFL_G3DCurveGetNowTranslation(work->work3D->emitterPaths[0], &pos);
            ParticleEmitter_SetPosition(emitter, &pos);
        }
    }
}

static void PokemonTradeDemoDown_AttachEmitterPath0(SPLEmitter *emitter) {
    ParticleEmitter_SetUserData(emitter, Particle_GetCallbackParam());
    ParticleEmitter_SetUpdateCallback(emitter, PokemonTradeDemoDown_FollowEmitterPath0);
}

// The emitter follows the second path
static void PokemonTradeDemoDown_FollowEmitterPath1(SPLEmitter *emitter, u32 type) {
    if (type != 0 && emitter != NULL) {
        PokemonTradeWork *work = ParticleEmitter_GetUserData(emitter);

        if (work->work3D->emitterPaths[1] != NULL) {
            VecFx32 pos = { 0, 0, 0 };

            GFL_G3DCurveGetNowTranslation(work->work3D->emitterPaths[1], &pos);
            ParticleEmitter_SetPosition(emitter, &pos);
        }
    }
}

static void PokemonTradeDemoDown_AttachEmitterPath1(SPLEmitter *emitter) {
    ParticleEmitter_SetUserData(emitter, Particle_GetCallbackParam());
    ParticleEmitter_SetUpdateCallback(emitter, PokemonTradeDemoDown_FollowEmitterPath1);
}

void PokemonTradeDemoDown_Start(PokemonTradeWork *work) {
    PokemonTradeDemoDown_StartBgmTimer(work);
    work->demoAnimDone = TRUE;
    MultiCellSprite_SetAnimation(work->multiCellSprite[0], 0);
    MultiCellSprite_Hide(work->multiCellSprite[0]);
    MultiCellSprite_Hide(work->multiCellSprite[1]);
    if (work->type == TRADE_TYPE_GTS_DEPOSIT) {
        VecFx32 pos = { 0, FX32_CONST(-23), FX32_CONST(10) };

        MultiCellSprite_SetPosition(work->multiCellSprite[0], &pos);
    }
    PokemonTrade2D_ScheduleMainPlaneVisible(work, 0x11);
    PokemonTrade2D_ScheduleSubPlaneVisible(work, 0);
    PokemonTradeDemoDown_InitSide(work, &work->sentPkmReturns, &work->sentPkmNoBounce, work->partnerInfo, TRUE);
    PokemonTradeDemoDown_InitSide(work, &work->recvPkmReturns, work->recvPkmNoBounce, work->myInfo, FALSE);
    PokemonTrade_SetState(work, PokemonTradeDemoDown_Init);
}

static void PokemonTradeDemoDown_Init(PokemonTradeWork *work) {
    PokemonTrade_DeleteAllResources(work);
    CellActorSystem_Delete();
    PokemonTrade2D_InitCellActorSystemMain(work);
    work->cellActorUnit = CellActorUnit_Create(3, 0, work->heapId);
    work->work3D = GFL_HeapAllocate(work->heapId, sizeof(PokemonTrade3DWork), TRUE, "pokemontrade_demo_down.c", 168);
    work->work3D->heapId = work->heapId;
    PokemonTrade2D_SetupSummaryBgs(work, FALSE);
    reg_G2S_DB_BLDCNT = 0;
    reg_G2_BLDCNT = 0;
    PokemonTrade3D_AddUnitAndInit(work, 5);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(work, 1, FALSE, PokemonTrade_GetPkm(work, 1), TRUE);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(work, 2, FALSE, PokemonTrade_GetPkm(work, 0), TRUE);
    PokemonTrade3D_AddPokemonMultiCellSpritePlain(work, 3, TRUE, PokemonTrade_GetPkm(work, 1), TRUE);
    MultiCellSprite_Hide(work->multiCellSprite[0]);
    MultiCellSprite_Hide(work->multiCellSprite[1]);
    MultiCellSprite_Hide(work->multiCellSprite[2]);
    MultiCellSprite_Hide(work->multiCellSprite[3]);
    PokemonTrade3D_InitParticleSystems(work->work3D);
    PokemonTrade3D_CreateIcaStreamsForMode(work->work3D, 3);
    PokemonTrade3D_SetupParticleSystemsLow(work->work3D);
    PokemonTradeDemoDown_SetTimer(work, DOWN_START_FRAME);
    PokemonTradeNegotiation_PlaySeByKeyA(work->timer);
    PokemonTrade_SetState(work, PokemonTradeDemoDown_Wait1);
    GFL_BGSystemSetEnabledBGsB(0x18);
}

static void PokemonTradeDemoDown_Wait1(PokemonTradeWork *work) {
    PokemonTradeNegotiation_PlaySeByKeyA(work->timer);
    PokemonTrade3D_SetupParticleSystemsHigh(work->work3D);
    PokemonTrade_SetState(work, PokemonTradeDemoDown_Wait2);
}

static void PokemonTradeDemoDown_Wait2(PokemonTradeWork *work) {
    PokemonTradeNegotiation_PlaySeByKeyA(work->timer);
    PokemonTrade_SetState(work, PokemonTradeDemoDown_Run);
}

// The scene, a step for each frame of the timeline
static void PokemonTradeDemoDown_Run(PokemonTradeWork *work) {
    VecFx32 position1;
    VecFx32 pos2;
    VecFx32 position3;
    VecFx32 position4;
    VecFx32 position5;
    VecFx32 position6;
    VecFx32 position7;
    VecFx32 position8;

    PokemonTradeNegotiation_PlaySeByKeyA(work->timer);
    if (work->timer == PokemonTradeDemoDown_Frame(1)) {
        MultiCellSprite_StartFade(work->multiCellSprite[0], 8, 8, 0, 0xffff);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(2)) {
        MultiCellSprite_StartFade(work->multiCellSprite[0], 16, 16, 0, 0xffff);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(3)) {
        PokemonTradeDemoDown_LoadResources(work);
        PokemonTradeDemoDown_CreateActor(work);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(4)) {
        PokemonTrade2D_ScheduleMainPlaneVisible(work, 0x11);
        PokemonTrade2D_ScheduleSubPlaneVisible(work, 0x18);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(4)) {
        MultiCellSprite_Hide(work->multiCellSprite[0]);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x356)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[0], 10, NULL, work);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x65)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[1], 1, NULL, work);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x9a)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[2], 2, NULL, work);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x356)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[8], 2, NULL, work);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0xe)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[3], 3, NULL, work);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x483)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[7], 3, NULL, work);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x9a)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[4], 4, PokemonTradeDemoDown_AttachEmitterPath0, work);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x152)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[5], 5, NULL, work);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x2bc)) {
        Particle_CreateEmitterWithCallback(work->work3D->systems[6], 6, PokemonTradeDemoDown_AttachEmitterPath1, work);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x47f)) {
        PokemonTradeDemoDown_LoadResources(work);
        PokemonTradeDemoDown_CreateActor(work);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x10a)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeDemoDown_Frame(20),
                    TRUE, work->heapId);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x12d)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeDemoDown_Frame(25), TRUE,
                    work->heapId);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x14a)) {
        MultiCellSprite_Show(work->multiCellSprite[2]);
        position1.x = FX32_CONST(-50);
        position1.y = FX32_CONST(-150);
        position1.z = FX32_CONST(10);
        MultiCellSprite_SetPosition(work->multiCellSprite[2], &position1);
        position1.x = FX32_CONST(-50);
        position1.y = FX32_CONST(-55);
        position1.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[2], PokemonTradeDemoDown_Frame(15), &position1, work->heapId);
        MultiCellSprite_PauseAnimation(work->multiCellSprite[2]);
        MultiCellSprite_GetScale(work->multiCellSprite[2], &position1);
        position1.x *= 1.2;
        position1.y *= 1.2;
        MultiCellSprite_SetScale(work->multiCellSprite[2], &position1);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x14b)) {
        MultiCellSprite_Show(work->multiCellSprite[3]);
        pos2.x = FX32_CONST(60);
        pos2.y = FX32_CONST(80);
        pos2.z = FX32_CONST(-10);
        MultiCellSprite_SetPosition(work->multiCellSprite[3], &pos2);
        pos2.y = FX32_CONST(5);
        pos2.x = FX32_CONST(60);
        pos2.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[3], PokemonTradeDemoDown_Frame(15), &pos2, work->heapId);
        MultiCellSprite_PauseAnimation(work->multiCellSprite[3]);
        MultiCellSprite_GetScale(work->multiCellSprite[3], &pos2);
        pos2.x *= 1.2;
        pos2.y *= 1.2;
        MultiCellSprite_SetScale(work->multiCellSprite[3], &pos2);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x154)) {
        position3.x = FX32_CONST(-50);
        position3.y = FX32_CONST(-55);
        position3.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Start(work->multiCellSpriteMoves[0], PokemonTradeDemoDown_Frame(28), &position3);
        position3.x = FX32_CONST(60);
        position3.y = FX32_CONST(5);
        position3.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Start(work->multiCellSpriteMoves[1], PokemonTradeDemoDown_Frame(28), &position3);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x170)) {
        PokemonTradeDemoDown_FreeMove(work, 0);
        PokemonTradeDemoDown_FreeMove(work, 1);
        position4.x = FX32_CONST(-150);
        position4.y = FX32_CONST(-55);
        position4.z = 0;
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[2], PokemonTradeDemoDown_Frame(46), &position4, work->heapId);
        position4.x = FX32_CONST(150);
        position4.y = FX32_CONST(5);
        position4.z = 0;
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[3], PokemonTradeDemoDown_Frame(46), &position4, work->heapId);
        work->multiCellSpriteMoves[0]->bounce = 1;
        work->multiCellSpriteMoves[1]->bounce = 1;
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x1b2)) {
        GFL_HeapFree(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = NULL;
        MultiCellSprite_Show(work->multiCellSprite[0]);
        MultiCellSprite_StartFade(work->multiCellSprite[0], 0, 0, 0, 0x7fff);
        position5.x = FX32_CONST(-150);
        position5.y = FX32_CONST(5);
        position5.z = FX32_CONST(-10);
        MultiCellSprite_SetPosition(work->multiCellSprite[0], &position5);
        position5.x = FX32_CONST(60);
        position5.y = FX32_CONST(5);
        position5.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[0], PokemonTradeDemoDown_Frame(103), &position5, work->heapId);
        MultiCellSprite_GetScale(work->multiCellSprite[0], &position5);
        position5.x *= 1.2;
        position5.y *= 1.2;
        MultiCellSprite_SetScale(work->multiCellSprite[0], &position5);
        GFL_HeapFree(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = NULL;
        MultiCellSprite_Show(work->multiCellSprite[1]);
        position6.x = FX32_CONST(150);
        position6.y = FX32_CONST(-55);
        position6.z = FX32_CONST(10);
        MultiCellSprite_SetPosition(work->multiCellSprite[1], &position6);
        position6.x = FX32_CONST(-45);
        position6.y = FX32_CONST(-55);
        position6.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[1], PokemonTradeDemoDown_Frame(103), &position6, work->heapId);
        MultiCellSprite_GetScale(work->multiCellSprite[1], &position6);
        position6.x *= 1.2;
        position6.y *= 1.2;
        MultiCellSprite_SetScale(work->multiCellSprite[1], &position6);
        work->multiCellSpriteMoves[0]->bounce = 1;
        work->multiCellSpriteMoves[1]->bounce = 1;
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x1f8)) {
        TradeMultiCellSpriteMove_Start(work->multiCellSpriteMoves[0], PokemonTradeDemoDown_Frame(128),
                                       &work->multiCellSpriteMoves[0]->end);
        TradeMultiCellSpriteMove_Start(work->multiCellSpriteMoves[1], PokemonTradeDemoDown_Frame(128),
                                       &work->multiCellSpriteMoves[1]->end);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x27d)) {
        PokemonTradeDemoDown_FreeMove(work, 0);
        PokemonTradeDemoDown_FreeMove(work, 1);
        position7.x = FX32_CONST(60);
        position7.y = FX32_CONST(100);
        position7.z = FX32_CONST(-10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[0]);
        work->multiCellSpriteMoves[0] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[0], PokemonTradeDemoDown_Frame(7), &position7, work->heapId);
        position7.x = FX32_CONST(-45);
        position7.y = FX32_CONST(-160);
        position7.z = FX32_CONST(10);
        TradeMultiCellSpriteMove_Free(work->multiCellSpriteMoves[1]);
        work->multiCellSpriteMoves[1] = TradeMultiCellSpriteMove_Create(
            work->multiCellSprite[1], PokemonTradeDemoDown_Frame(7), &position7, work->heapId);
    }
    PokemonTradeDemoDown_Frame(0x48b);
    if (work->timer == PokemonTradeDemoDown_Frame(0x48e)) {
        if (work->recvPkmReturns == 0) {
            PokemonTradeDemoDown_ShowSprite(work, 3);
            PokemonTradeDemoDown_StartMove(work, 3);
            MultiCellSprite_StartFade(work->multiCellSprite[3], 16, 16, 0, 0x7fff);
        } else {
            PokemonTradeDemoDown_ShowSprite(work, 3);
            MultiCellSprite_Hide(work->multiCellSprite[3]);
            PokemonTradeDemoDown_ShowSprite(work, 1);
            PokemonTradeDemoDown_StartMove(work, 3);
            MultiCellSprite_StartFade(work->multiCellSprite[1], 16, 16, 0, 0x7fff);
        }
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x48f)) {
        MultiCellSprite_StartFade(work->multiCellSprite[3], 8, 8, 0, 0x7fff);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x490)) {
        MultiCellSprite_StartFade(work->multiCellSprite[3], 0, 0, 0, 0x7fff);
    }
    if (PokemonTradeDemoDown_Frame(0x48e) < work->timer && work->recvPkmReturns != 0 &&
        work->multiCellSpriteMoves[3] != NULL && work->multiCellSpriteMoves[3]->frame == 9) {
        MultiCellSprite_GetPosition(work->multiCellSprite[1], &position8);
        MultiCellSprite_SetPosition(work->multiCellSprite[3], &position8);
        MultiCellSprite_Show(work->multiCellSprite[3]);
        MultiCellSprite_Hide(work->multiCellSprite[1]);
        work->multiCellSpriteMoves[3]->multiCellSprite = work->multiCellSprite[3];
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x4a0)) {
        MultiCellSprite_ResumeAnimation(work->multiCellSprite[3]);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x28b)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeDemoDown_Frame(10),
                    TRUE, work->heapId);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x2b5)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeDemoDown_Frame(25), TRUE,
                    work->heapId);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x380)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0x7fff, PokemonTradeDemoDown_Frame(30),
                    TRUE, work->heapId);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x3ca)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0x7fff, PokemonTradeDemoDown_Frame(30), TRUE,
                    work->heapId);
    }
    if (work->timer == PokemonTradeDemoDown_Frame(0x4c1)) {
        PokemonTradeDemoDown_FreeMove(work, 0);
        PokemonTradeDemoDown_FreeMove(work, 1);
        PokemonTrade3D_RemoveCurrentUnit(work);
        PokemonTrade_SetState(work, PokemonTradeDemoDown_End);
    }
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[0], work);
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[1], work);
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[2], work);
    TradeMultiCellSpriteMove_Update(work->multiCellSpriteMoves[3], work);
}
