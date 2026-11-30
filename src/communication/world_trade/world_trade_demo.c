// The ROM names this file worldtrade_demo.c.
#include "types.h"
#include "app/ui/ui_scene.h"
#include "communication/pokemon_trade/pokemon_trade.h"
#include "communication/world_trade/world_trade_local.h"
#include "constants/pokemon.h"
#include "demo/evolution/evolution_demo.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "nitro/gx.h"
#include "pml/pml_evolution.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/player/player_world_trade_data.h"
#include "system/save_data/save_data_box.h"

// Subprocess steps while the trade demo and a resulting evolution run.
enum {
    DEMO_WAIT_TRADE = 0,
    DEMO_WAIT_EVOLUTION = 1,
};

// The Global Trade Station's trade demo, and the evolution demo of a Pokémon that evolves by the trade. The names are
// ours, guessed

static PartyPkm *Demo_GetTradePokemon(WorldTradeWork *work, int mode);
static void Demo_StoreTradedPokemon(WorldTradeWork *work);

int WorldTrade_Demo_Init(WorldTradeWork *work, int seq) {
    PokemonTradeGtsParam *param;
    const GameProcFunctions *procs;

    WorldTrade_ExitGraphics(work);
    work->subProcParam =
        GFL_HeapAllocate(HEAPID_WORLD_TRADE, sizeof(PokemonTradeGtsParam), FALSE, "worldtrade_demo.c", 94);
    MI_CpuFill8(work->subProcParam, 0, sizeof(PokemonTradeGtsParam));
    param = work->subProcParam;
    work->sentPokemon = WorldTrade_AllocPartyPkm(HEAPID_WORLD_TRADE);
    param->gameData = GSYS_GetGameData(work->param->gsys);
    param->myStatus = work->param->mystatus;

    switch (work->subProcessMode) {
    case WT_MODE_UPLOAD:
        param->recvPkm = param->sendPkm = WorldTradeData_GetPkmPtr(work->param->worldTrade_data);
        param->partnerStatus = work->partnerStatus = WorldTrade_MakePartnerStatus(&work->uploadPokemonData);
        procs = &POKEMON_TRADE_GTS_DEPOSIT_PROC_FUNCTIONS;
        break;
    case WT_MODE_DOWNLOAD:
        if (work->uploadPokemonData.isTrade) {
            param->recvPkm = (PartyPkm *)work->uploadPokemonData.postData;
        } else {
            param->recvPkm = WorldTradeData_GetPkmPtr(work->param->worldTrade_data);
        }
        param->sendPkm = param->recvPkm;
        param->partnerStatus = work->partnerStatus = WorldTrade_MakePartnerStatus(&work->uploadPokemonData);
        procs = &POKEMON_TRADE_GTS_WITHDRAW_PROC_FUNCTIONS;
        break;
    case WT_MODE_DOWNLOAD_EX:
        param->recvPkm = work->uploadPokemonData.isTrade ? (PartyPkm *)work->uploadPokemonData.postData
                                                         : WorldTradeData_GetPkmPtr(work->param->worldTrade_data);
        WorldTradeData_GetPkm(work->param->worldTrade_data, work->sentPokemon);
        param->sendPkm = work->sentPokemon;
        param->partnerStatus = work->partnerStatus = WorldTrade_MakePartnerStatus(&work->uploadPokemonData);
        procs = &POKEMON_TRADE_GTS_TRADE_PROC_FUNCTIONS;
        break;
    case WT_MODE_EXCHANGE:
        copyPartyPkm(work->demoPokemon, work->sentPokemon);
        param->sendPkm = work->demoPokemon;
        param->recvPkm = (PartyPkm *)work->downloadPokemonData[work->touchTrainerPosition].postData;
        param->partnerStatus = work->partnerStatus =
            WorldTrade_MakePartnerStatus(&work->downloadPokemonData[work->touchTrainerPosition]);
        procs = &POKEMON_TRADE_GTS_TRADE_PROC_FUNCTIONS;
        break;
    default:
        GFL_ASSERT(0);
        break;
    }

    QueueGameProc(work->procManager, OVERLAY_POKEMON_TRADE, procs, work->subProcParam);
    work->subprocFlag = 1;
    work->subLcdBgKeep = 0;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Demo_Main(WorldTradeWork *work, int seq) {
    int ret = WT_SEQUENCE_MAIN;
    EvolutionDemoParam *evolution;

    switch (work->subprocessSequence) {
    case DEMO_WAIT_TRADE:
        if (work->procResult) {
            break;
        }
        if (work->subProcessMode == WT_MODE_EXCHANGE) {
            PartyPkm *pkm;
            u32 species;
            u32 method;

            pkm = Demo_GetTradePokemon(work, work->subProcessMode);
            PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
            species = CheckEvolveSpecies(NULL, pkm, 1, (u32)work->sentPokemon,
                                         GameData_GetSeason(GSYS_GetGameData(work->param->gsys)), &method,
                                         HEAPID_WORLD_TRADE);
            if (species != 0) {
                if (work->subProcParam != NULL) {
                    GFL_HeapFree(work->subProcParam);
                    work->subProcParam = NULL;
                }
                work->subProcParam =
                    GFL_HeapAllocate(HEAPID_WORLD_TRADE, sizeof(EvolutionDemoParam), FALSE, "worldtrade_demo.c", 235);
                MI_CpuFill8(work->subProcParam, 0, sizeof(EvolutionDemoParam));
                evolution = work->subProcParam;
                evolution->gameData = GSYS_GetGameData(work->param->gsys);
                evolution->party = PokemonParty_Create(HEAPID_WORLD_TRADE);
                PokemonParty_AddPkm(evolution->party, pkm);
                evolution->species = species;
                evolution->partyIndex = 0;
                evolution->method = method;
                evolution->fromField = 1;
                evolution->canCancel = FALSE;
                GFL_OvlUnload(OVERLAY_APP_UI);
                QueueGameProc(work->procManager, OVERLAY_EVOLUTION_DEMO, &EVOLUTION_DEMO_PROC_FUNCTIONS,
                              work->subProcParam);
                work->subprocessSequence = DEMO_WAIT_EVOLUTION;
            } else {
                WorldTrade_SubProcessChange(work, WORLD_TRADE_TITLE, 0);
                ret = WT_SEQUENCE_FADEOUT;
            }
        } else if (work->subProcessMode == WT_MODE_DOWNLOAD || work->subProcessMode == WT_MODE_DOWNLOAD_EX) {
            PartyPkm *pkm;
            PartyPkm *sent;
            u32 species;
            u32 method;

            pkm = Demo_GetTradePokemon(work, work->subProcessMode);
            sent = WorldTrade_AllocPartyPkm(HEAPID_WORLD_TRADE);
            WorldTradeData_GetPkm(work->param->worldTrade_data, sent);
            if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL) !=
                    PokemonParty_GetParam(sent, PKM_PARAM_SPECIES, NULL) ||
                PokemonParty_GetParam(pkm, PKM_PARAM_PID, NULL) != PokemonParty_GetParam(sent, PKM_PARAM_PID, NULL)) {
                PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
                species = 0;
                if (work->checkEvolution) {
                    work->checkEvolution = FALSE;
                    species = CheckEvolveSpecies(NULL, pkm, 1, (u32)sent,
                                                 GameData_GetSeason(GSYS_GetGameData(work->param->gsys)), &method,
                                                 HEAPID_WORLD_TRADE);
                }
                if (species != 0) {
                    if (work->subProcParam != NULL) {
                        GFL_HeapFree(work->subProcParam);
                        work->subProcParam = NULL;
                    }
                    work->subProcParam = GFL_HeapAllocate(HEAPID_WORLD_TRADE, sizeof(EvolutionDemoParam), FALSE,
                                                          "worldtrade_demo.c", 304);
                    MI_CpuFill8(work->subProcParam, 0, sizeof(EvolutionDemoParam));
                    evolution = work->subProcParam;
                    evolution->gameData = GSYS_GetGameData(work->param->gsys);
                    evolution->party = PokemonParty_Create(HEAPID_WORLD_TRADE);
                    PokemonParty_AddPkm(evolution->party, pkm);
                    evolution->species = species;
                    evolution->partyIndex = 0;
                    evolution->method = method;
                    evolution->fromField = 1;
                    evolution->canCancel = FALSE;
                    GFL_OvlUnload(OVERLAY_APP_UI);
                    QueueGameProc(work->procManager, OVERLAY_EVOLUTION_DEMO, &EVOLUTION_DEMO_PROC_FUNCTIONS,
                                  work->subProcParam);
                    work->subprocessSequence = DEMO_WAIT_EVOLUTION;
                } else {
                    WorldTrade_SubProcessChange(work, WORLD_TRADE_TITLE, 0);
                    ret = WT_SEQUENCE_FADEOUT;
                }
            } else {
                WorldTrade_SubProcessChange(work, WORLD_TRADE_TITLE, 0);
                ret = WT_SEQUENCE_FADEOUT;
            }
            GFL_HeapFree(sent);
        } else {
            WorldTrade_SubProcessChange(work, WORLD_TRADE_TITLE, 0);
            ret = WT_SEQUENCE_FADEOUT;
        }
        break;
    case DEMO_WAIT_EVOLUTION:
        if (work->procResult) {
            break;
        }
        if (work->subProcParam != NULL) {
            PartyPkm *pkm;

            evolution = work->subProcParam;
            pkm = Demo_GetTradePokemon(work, work->subProcessMode);
            copyPartyPkm(PokemonParty_GetPkm(evolution->party, 0), pkm);
            PokemonParty_SetParam(pkm, PKM_PARAM_HAPPINESS, 70);
            GFL_HeapFree(evolution->party);
            GFL_HeapFree(work->subProcParam);
            work->subProcParam = NULL;
        }
        Demo_StoreTradedPokemon(work);
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
        GFL_OvlLoad(OVERLAY_APP_UI);
        WorldTrade_SubProcessChange(work, WORLD_TRADE_UPLOAD, WT_MODE_POKEMON_EVO_SAVE);
        ret = WT_SEQUENCE_FADEOUT;
        break;
    }
    return ret;
}

int WorldTrade_Demo_End(WorldTradeWork *work, int seq) {
    if (work->partnerStatus != NULL) {
        GFL_HeapFree(work->partnerStatus);
        work->partnerStatus = NULL;
    }
    GFL_HeapFree(work->sentPokemon);
    if (work->subProcParam != NULL) {
        GFL_HeapFree(work->subProcParam);
        work->subProcParam = NULL;
    }
    work->checkEvolution = FALSE;
    WorldTrade_InitGraphics(work);
    WorldTrade_SubProcessUpdate(work);
    G2_BlendNone();
    return WT_SEQUENCE_INIT;
}

PlayerInfo *WorldTrade_MakePartnerStatus(Dpw_Tr_Data *dtd) {
    PlayerInfo *info = PlayerInfo_Create(HEAPID_WORLD_TRADE);

    PlayerInfo_Init(info);
    copyTrainerName(info, dtd->name);
    PlayerInfo_SetVersion(info, dtd->versionCode);
    PlayerInfo_SetRegion(info, dtd->langCode);
    setTrainerGender(info, dtd->gender);
    PlayerInfo_SetUnionView(info, dtd->trainerType);
    PlayerInfo_SetCountryAndProvince(info, dtd->countryCode, dtd->localCode);
    info->id = dtd->trainerID;
    info->profileId = dtd->id;
    return info;
}

static PartyPkm *Demo_GetTradePokemon(WorldTradeWork *work, int mode) {
    if (mode == WT_MODE_EXCHANGE) {
        return (PartyPkm *)work->downloadPokemonData[work->touchTrainerPosition].postData;
    }
    if (mode == WT_MODE_DOWNLOAD_EX) {
        return (PartyPkm *)work->uploadPokemonData.postData;
    }
    if (mode == WT_MODE_DOWNLOAD) {
        return (PartyPkm *)work->uploadPokemonData.postData;
    }
    // "The mode passed is wrong"
    GFL_ASSERT_MESSAGE(
        FALSE, "\x93\x6e\x82\xb7\x83\x82\x81\x5b\x83\x68\x82\xf0\x8a\xd4\x88\xe1\x82\xc1\x82\xc4\x82\xa2\x82\xe9");
    return NULL;
}

static void Demo_StoreTradedPokemon(WorldTradeWork *work) {
    PartyPkm *pkm = Demo_GetTradePokemon(work, work->subProcessMode);

    if (work->evoPokemonInfo.boxNumber == BOX_TRAY_PARTY) {
        WorldTrade_CopyPartyPkm(pkm, PokemonParty_GetPkm(work->param->myParty, work->evoPokemonInfo.pos));
    } else {
        int box = 0;
        int slot = 0;

        BoxSaveAccessor_ClearPkm(work->param->myBox, work->evoPokemonInfo.boxNumber, work->evoPokemonInfo.pos);
        BoxSaveAccessor_GetNextFreeBoxSlot(work->param->myBox, &box, &slot);
        BoxSaveAccessor_InsertPkmCore(work->param->myBox, box, PokemonParty_ToBoxPkm(pkm));
    }
}
