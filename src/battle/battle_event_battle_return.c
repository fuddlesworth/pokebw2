// Named after the string event_battle_return.c the overlay embeds
#include "types.h"
#include "app/name_input/name_input_setup.h"
#include "app/pokedex/pokedex_registration.h"
#include "battle/battle_event_battle_return.h"
#include "battle/battle_result.h"
#include "battle/entree_forest_capture/entree_forest_capture_event_return.h"
#include "constants/abilities.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/items.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "demo/evolution/evolution_demo.h"
#include "field/event/event_burmy_form.h"
#include "field/player/player_state.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_evolution.h"
#include "pml/pml_met_data.h"
#include "pml/pml_pokemon_party.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_record.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/zone/zone_data.h"

enum {
    STEP_APPLY_RESULT,
    STEP_WAIT_POKEDEX_REGISTRATION,
    STEP_WAIT_NAME_ENTRY,
    STEP_STORE_CAUGHT,
    STEP_CHECK_EVOLUTIONS,
    STEP_WAIT_EVOLUTION,
    STEP_END,
};

// Set once the player knows whose PC the boxes are
#define FLAG_BATTLE_RETURN_BOX_MESSAGE 0x96b

// An entry of file 0 of archive 151 by the field environment's bgType; BattleViewEffectBgData in btlv_effect.c names
// the record whole, and only the terrain of Burmy's form is read here
typedef struct {
    u8 light;
    u8 seasonal;
    u8 fieldIds[20];
    // The stage of each of the battle's 20 terrains, which is also the terrain Burmy changes its form for, then two
    // bytes that are 0x30 in every record
    u8 burmyTerrain[0x16];
} BattleBgData;

typedef struct {
    NameEntryParam *nameEntry;
    // The player's name, then the nickname
    StringBuf *name;
    // The caught Pokémon
    PartyPkm *pkm;
    PokedexRegistrationParam dex;
    // Where the Pokémon goes when the party is full
    StringBuf *boxMessage;
    u32 box;
    EvolutionDemoParam *evolutionDemo;
    // The party slot evolveMask's lowest bit stands for
    u16 evolveSlot;
    // The party slots whose Pokémon leveled up in the battle, which may evolve
    u16 evolveMask;
    u16 heapId;
    GameProcManager *procManager;
    // Set once the music is ready for the evolutions
    BOOL musicDone;
    BOOL musicFading;
} EventBattleReturnWork;

static BOOL EventBattleReturn_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EventBattleReturn_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EventBattleReturn_Main(GameProc *proc, u32 *state, void *param, void *work);
static void EventBattleReturn_CheckLevelUps(EventBattleReturnWork *work, EventBattleReturnParam *prm);
static void EventBattleReturn_PickupItems(PokemonParty *party);
static void EventBattleReturn_NaturalCure(PokemonParty *party);
static void EventBattleReturn_BurmyForms(EventBattleReturnParam *prm, PokemonParty *party, u32 terrain);
static u8 EventBattleReturn_GetBurmyTerrain(BattleFieldSituation *situation, HeapID heapId);
static void EventBattleReturn_ShayminForms(EventBattleReturnParam *prm, PokemonParty *party);
static void EventBattleReturn_HealBall(PartyPkm *pkm);

// Pickup's chances, in percent, cumulative: an item of sPickupItems from the slot for the level onwards
static const u8 sPickupChances[9] = { 30, 40, 50, 60, 70, 80, 90, 94, 98 };

// Honey Gather's chance of Honey, in percent, by tens of levels
static const u8 sHoneyGatherChances[10] = { 5, 10, 15, 20, 25, 30, 35, 40, 45, 50 };

// Pickup's rare items, for the last two percent, from the slot for the level onwards
static const u16 sPickupRareItems[11] = {
    ITEM_HYPER_POTION, ITEM_NUGGET, ITEM_KINGS_ROCK,  ITEM_FULL_RESTORE, ITEM_ETHER,       ITEM_IRON_BALL,
    ITEM_PRISM_SCALE,  ITEM_ELIXIR, ITEM_PRISM_SCALE, ITEM_LEFTOVERS,    ITEM_PRISM_SCALE,
};

// Pickup's items, from the slot for the level onwards
// clang-format off
static const u16 sPickupItems[18] = {
    ITEM_POTION,       ITEM_ANTIDOTE, ITEM_SUPER_POTION, ITEM_GREAT_BALL, ITEM_REPEL,       ITEM_ESCAPE_ROPE,
    ITEM_FULL_HEAL,    ITEM_HYPER_POTION, ITEM_ULTRA_BALL, ITEM_REVIVE,   ITEM_RARE_CANDY,  ITEM_SUN_STONE,
    ITEM_MOON_STONE,   ITEM_HEART_SCALE, ITEM_FULL_RESTORE, ITEM_MAX_REVIVE, ITEM_PP_UP,    ITEM_MAX_ELIXIR,
};

// clang-format on

const GameProcFunctions EVENT_BATTLE_RETURN_PROC_FUNCTIONS = {
    EventBattleReturn_Init,
    EventBattleReturn_Main,
    EventBattleReturn_Exit,
};

static BOOL EventBattleReturn_Init(GameProc *proc, u32 *state, void *param, void *data) {
    EventBattleReturnWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BATTLE_RETURN, 0x1000);
    work = GFL_ProcInitSubsystem(proc, sizeof(EventBattleReturnWork), HEAPID_BATTLE_RETURN);
    work->name = GFL_StringBufCreate(32, HEAPID_BATTLE_RETURN);
    work->nameEntry = NULL;
    work->pkm = NULL;
    work->boxMessage = NULL;
    work->box = 0;
    work->evolutionDemo = NULL;
    work->heapId = HEAPID_BATTLE_RETURN;
    work->procManager = CreateGameProcManager(work->heapId);
    work->musicDone = FALSE;
    work->musicFading = FALSE;
    return TRUE;
}

static BOOL EventBattleReturn_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    EventBattleReturnWork *work = data;

    FreeGameProcManager(work->procManager);
    if (work->boxMessage != NULL) {
        GFL_StringBufFree(work->boxMessage);
    }
    GFL_StringBufFree(work->name);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_BATTLE_RETURN);
    return TRUE;
}

static BOOL EventBattleReturn_Main(GameProc *proc, u32 *state, void *param, void *data) {
    EventBattleReturnWork *work = data;
    EventBattleReturnParam *prm = param;
    BOOL procRunning;
    PokemonParty *party;
    PlayerInfo *playerInfo;
    PokemonDexSave *pokedex;
    BoxSaveAccessor *boxes;
    s32 money;
    MessageData *messageData;
    PlayerState *playerState;
    u32 metKind;
    BOOL nationalDex;
    BOOL firstCatch;
    int box;
    int slot;
    BOOL nickname;
    StringBuf *oldName;
    u16 species;
    u32 evolveSlot;
    PartyPkm *pkm;
    u32 method;
    EvolutionDemoParam *demo;

    procRunning = GFL_ProcManagerUpdate(work->procManager);
    if (procRunning == TRUE) {
        return FALSE;
    }
    switch (*state) {
    case STEP_APPLY_RESULT:
        party = GameData_GetParty(prm->gameData);
        playerInfo = GetGameDataPlayerInfo(prm->gameData);
        pokedex = GameData_GetPokedex(prm->gameData);
        boxes = GameData_GetBoxSaveAccessor(prm->gameData);
        work->evolveSlot = 0;
        work->evolveMask = 0;
        if (prm->setup->battleType <= BTL_TYPE_TRAINER) {
            EventBattleReturn_CheckLevelUps(work, prm);
            PokemonParty_Copy(prm->setup->party[0], party);
            pokerusHandler(party);
            pokerusSpread(party);
            if (prm->setup->result == BATTLE_RESULT_VICTORY) {
                EventBattleReturn_PickupItems(party);
            }
            EventBattleReturn_BurmyForms(prm, party,
                                         EventBattleReturn_GetBurmyTerrain(&prm->setup->fieldSituation, work->heapId));
            EventBattleReturn_ShayminForms(prm, party);
            money = prm->setup->moneyChange;
            if (money > 0) {
                addCashToTotal(getTrainerCardDataBlkAddress(prm->gameData), money);
            } else if (money < 0) {
                subCashFromTotal(getTrainerCardDataBlkAddress(prm->gameData), -money);
            }
        }
        EventBattleReturn_NaturalCure(party);
        if (prm->setup->result == BATTLE_RESULT_CAPTURE) {
            work->pkm = PokemonParty_GetPkm(prm->setup->party[1], prm->setup->capturedSlot);
            if (PokemonParty_GetPkmCount(party) >= PokemonParty_GetCapacity(party)) {
                box = BoxSaveAccessor_GetLastOpenedBox(boxes);
                slot = 0;
                BoxSaveAccessor_GetNextFreeBoxSlot(boxes, &box, &slot);
                work->box = box;
                messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEDEX_DETAIL,
                                                        HEAPID_BATTLE_RETURN);
                work->boxMessage = GFL_MessageDataLoadStringBufferNew(
                    messageData, EventWork_FlagGet(GameData_GetEventWork(prm->gameData), FLAG_BATTLE_RETURN_BOX_MESSAGE)
                                     ? 0xb2
                                     : 0xb1);
                GFL_MessageDataFree(messageData);
            }
            playerState = GameData_GetPlayerState(prm->gameData);
            metKind = 0;
            if (PokemonParty_GetParam(work->pkm, PKM_PARAM_N_POKEMON, NULL)) {
                metKind = 7;
            }
            PokemonParty_SetupMetData(work->pkm, metKind, playerInfo,
                                      ZoneData_GetPlaceNameID(PlayerState_GetZoneID(playerState)), work->heapId);
            nationalDex = PokemonDex_IsNationalObtained(pokedex);
            firstCatch = FALSE;
            if (!PokemonDex_IsCaught(pokedex, PokemonParty_GetParam(work->pkm, PKM_PARAM_SPECIES, NULL))) {
                firstCatch = TRUE;
            }
            PokemonDex_RegistPkm(pokedex, work->pkm);
            addPkmToDex(pokedex, work->pkm);
            work->dex.pkm = work->pkm;
            work->dex.nationalDex = nationalDex;
            work->dex.boxMessage = work->boxMessage;
            work->dex.boxes = boxes;
            work->dex.box = work->box;
            work->dex.gameData = prm->gameData;
            if (firstCatch) {
                work->dex.mode = 0;
            } else {
                work->dex.mode = 1;
            }
            QueueGameProc(work->procManager, OVERLAY_ID(297), &POKEDEX_REGISTRATION_PROC_FUNCTIONS, &work->dex);
            (*state)++;
        } else {
            *state = STEP_CHECK_EVOLUTIONS;
        }
        break;
    case STEP_WAIT_POKEDEX_REGISTRATION:
        if (procRunning != TRUE) {
            boxes = GameData_GetBoxSaveAccessor(prm->gameData);
            nickname = FALSE;
            if (work->dex.nickname == TRUE) {
                nickname = TRUE;
            }
            if (nickname) {
                work->nameEntry =
                    pokemonNameEntry(work->heapId, work->pkm, 10, NULL, work->boxMessage, boxes, work->box,
                                     getTrainerGameInfoAddress(GameData_GetSaveControl(prm->gameData)));
                QueueGameProc(work->procManager, OVERLAY_ID(280), &NAME_ENTRY_PROC_FUNCTIONS, work->nameEntry);
                (*state)++;
            } else {
                *state = STEP_STORE_CAUGHT;
            }
        } else {
            return FALSE;
        }
        break;
    case STEP_WAIT_NAME_ENTRY:
        if (procRunning != TRUE) {
            if (NameEntryParam_IsCanceled(work->nameEntry) == FALSE) {
                oldName = GFL_StringBufCreate(32, work->heapId);
                NameEntryParam_GetName(work->nameEntry, work->name);
                PokemonParty_GetParam(work->pkm, PKM_PARAM_NICKNAME, oldName);
                PokemonParty_SetParam(work->pkm, PKM_PARAM_NICKNAME, (u32)work->name);
                if (NameEntryParam_CompareName(work->nameEntry, oldName) == FALSE) {
                    RecordAddOne(GameData_GetRecords(prm->gameData), 0x1e);
                }
                GFL_StringBufFree(oldName);
            }
            NameEntryParam_Free(work->nameEntry);
            work->nameEntry = NULL;
            (*state)++;
        } else {
            return FALSE;
        }
        break;
    case STEP_STORE_CAUGHT:
        party = GameData_GetParty(prm->gameData);
        EventBattleReturn_HealBall(work->pkm);
        if (work->boxMessage == NULL) {
            PokemonParty_AddPkm(party, work->pkm);
        } else {
            BoxSaveAccessor_InsertPkm(GameData_GetBoxSaveAccessor(prm->gameData), PokemonParty_GetBoxPkm(work->pkm));
        }
        (*state)++;
        break;
    case STEP_CHECK_EVOLUTIONS:
        if (!work->musicDone) {
            if (prm->setup->result == BATTLE_RESULT_CAPTURE && work->evolveMask != 0) {
                if (!work->musicFading) {
                    GFL_SoundBGMFadeOut(30);
                    work->musicFading = TRUE;
                } else if (!GFL_SoundBGMIsFading()) {
                    GFL_SoundBGMStopImmediate();
                    work->musicDone = TRUE;
                }
            } else {
                work->musicDone = TRUE;
            }
        } else if (work->evolveMask != 0) {
            species = 0;
            party = GameData_GetParty(prm->gameData);
            *state = STEP_END;
            while (work->evolveMask != 0) {
                if (work->evolveMask & 1) {
                    pkm = PokemonParty_GetPkm(party, work->evolveSlot);
                    species = CheckEvolveSpecies(party, pkm, 0, prm->setup->fieldSituation.env.zoneId,
                                                 GameData_GetSeason(prm->gameData), &method, work->heapId);
                    evolveSlot = work->evolveSlot;
                }
                work->evolveMask = work->evolveMask >> 1;
                work->evolveSlot++;
                if (species != 0) {
                    demo =
                        GFL_HeapAllocate(work->heapId, sizeof(EvolutionDemoParam), FALSE, "event_battle_return.c", 465);
                    demo->gameData = prm->gameData;
                    demo->party = party;
                    demo->species = species;
                    demo->partyIndex = evolveSlot;
                    demo->method = method;
                    demo->fromField = 0;
                    demo->canCancel = TRUE;
                    work->evolutionDemo = demo;
                    QueueGameProc(work->procManager, OVERLAY_EVOLUTION_DEMO, &EVOLUTION_DEMO_PROC_FUNCTIONS, demo);
                    *state = STEP_WAIT_EVOLUTION;
                    break;
                }
            }
        } else {
            *state = STEP_END;
        }
        break;
    case STEP_WAIT_EVOLUTION:
        if (procRunning != TRUE) {
            GFL_HeapFree(work->evolutionDemo);
            work->evolutionDemo = NULL;
            if (work->evolveMask != 0) {
                *state = STEP_CHECK_EVOLUTIONS;
            } else {
                (*state)++;
            }
        } else {
            return FALSE;
        }
        break;
    case STEP_END:
    default:
        return TRUE;
    }
    return FALSE;
}

// Marks the party slots whose Pokémon gained a level in the battle, which may evolve
static void EventBattleReturn_CheckLevelUps(EventBattleReturnWork *work, EventBattleReturnParam *prm) {
    BattleSetup *setup = prm->setup;
    PokemonParty *party;
    int count;
    int i;
    u32 levelBefore;

    switch (setup->result) {
    case BATTLE_RESULT_VICTORY:
    case BATTLE_RESULT_FLEE:
    case BATTLE_RESULT_CAPTURE:
        switch (setup->battleType) {
        case BTL_TYPE_WILD:
        case BTL_TYPE_TRAINER:
            party = GameData_GetParty(prm->gameData);
            count = PokemonParty_GetPkmCount(party);
            for (i = 0; i < count; i++) {
                PartyPkm *before = PokemonParty_GetPkm(party, i);
                PartyPkm *after = PokemonParty_GetPkm(prm->setup->party[0], i);

                levelBefore = PokemonParty_GetParam(before, PKM_PARAM_LEVEL, NULL);
                if (levelBefore < PokemonParty_GetParam(after, PKM_PARAM_LEVEL, NULL)) {
                    work->evolveMask |= 1 << i;
                }
            }
            break;
        }
        break;
    }
}

// Pickup and Honey Gather
static void EventBattleReturn_PickupItems(PokemonParty *party) {
    int i;
    int j;
    PartyPkm *pkm;
    u16 species;
    u16 item;
    u8 ability;
    int rand;
    u8 levelSlot;
    u8 level;
    int level10;

    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        pkm = PokemonParty_GetPkm(party, i);
        species = PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
        item = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
        ability = PokemonParty_GetParam(pkm, PKM_PARAM_ABILITY, NULL);
        if (ability == ABILITY_PICKUP && species != 0 && species != SPECIES_EGG && item == 0 && GFL_RandomLC(10) == 0) {
            rand = GFL_RandomLC(100);
            levelSlot = (PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL) - 1) / 10;
            if (levelSlot >= 10) {
                levelSlot = 9;
            }
            for (j = 0; j < 9; j++) {
                if (sPickupChances[j] > rand) {
                    PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, sPickupItems[levelSlot + j]);
                    break;
                } else if (rand >= 98 && rand <= 99) {
                    PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, sPickupRareItems[levelSlot + (99 - rand)]);
                    break;
                }
            }
        }
        if (ability == ABILITY_HONEY_GATHER && species != 0 && species != SPECIES_EGG && item == 0) {
            j = 0;
            level10 = 10;
            level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
            while (level10 < level) {
                level10 += 10;
                j++;
            }
            if (GFL_RandomLC(100) < sHoneyGatherChances[j]) {
                PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, ITEM_HONEY);
            }
        }
    }
}

// Natural Cure cures the party's status after the battle
static void EventBattleReturn_NaturalCure(PokemonParty *party) {
    int i;
    PartyPkm *pkm;
    u16 species;
    u8 ability;

    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        pkm = PokemonParty_GetPkm(party, i);
        species = PokemonParty_GetParam(pkm, PKM_PARAM_LEGAL_SPECIES, NULL);
        ability = PokemonParty_GetParam(pkm, PKM_PARAM_ABILITY, NULL);
        if (ability == ABILITY_NATURAL_CURE && species != 0 && species != SPECIES_EGG) {
            PokemonParty_SetStatusCond(pkm, 0);
        }
    }
}

// Changes the form of each Burmy that appeared in the battle for the battle's terrain
static void EventBattleReturn_BurmyForms(EventBattleReturnParam *prm, PokemonParty *party, u32 terrain) {
    int i;

    if (prm->setup->battleType == BTL_TYPE_FACILITY || prm->setup->battleType == BTL_TYPE_COMM) {
        return;
    }
    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        if (prm->setup->appeared[i]) {
            burmyTransform(prm->gameData, PokemonParty_GetPkm(party, i), terrain);
        }
    }
}

// The terrain Burmy changes its form for, from the battle's background
static u8 EventBattleReturn_GetBurmyTerrain(BattleFieldSituation *situation, HeapID heapId) {
    BattleBgData *data = GFL_ArcSystemReadHeapNew(ARCID_BATTLE_BG_DATA, 0, heapId);
    u8 terrain = data[situation->env.bgType].burmyTerrain[situation->env.terrain];

    GFL_HeapFree(data);
    return terrain;
}

// Registers each Shaymin that appeared in the battle in the Pokédex again, for its form
static void EventBattleReturn_ShayminForms(EventBattleReturnParam *prm, PokemonParty *party) {
    int i;
    PartyPkm *pkm;

    switch (prm->setup->battleType) {
    case BTL_TYPE_WILD:
    case BTL_TYPE_TRAINER:
        for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
            if (prm->setup->appeared[i]) {
                pkm = PokemonParty_GetPkm(party, i);
                if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL) == SPECIES_SHAYMIN) {
                    PokemonDex_RegistPkm(GameData_GetPokedex(prm->gameData), pkm);
                }
            }
        }
        break;
    }
}

// A Pokémon caught in a Heal Ball comes out healed
static void EventBattleReturn_HealBall(PartyPkm *pkm) {
    BOOL wasEncrypted = PokemonParty_DecryptPkm(pkm);

    if (PokemonParty_GetParam(pkm, PKM_PARAM_POKEBALL, NULL) == ITEM_HEAL_BALL) {
        PokemonParty_SetParam(pkm, PKM_PARAM_HP, PokemonParty_GetParam(pkm, PKM_PARAM_MAX_HP, NULL));
        PokemonParty_SetStatusCond(pkm, 0);
    }
    PokemonParty_EncryptPkm(pkm, wasEncrypted);
}
