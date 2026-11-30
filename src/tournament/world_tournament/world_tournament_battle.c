// The ROM names this file wbt_battle.c.
#include "tournament/world_tournament/world_tournament_battle.h"
#include "types.h"
#include "battle/battle_result.h"
#include "battle/facility/facility_tool.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "constants/trainer_classes.h"
#include "constants/trainers.h"
#include "constants/vars.h"
#include "demo/comm_battle/comm_battle_demo.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "field/script/script.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/mi.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "pml/pml_trainer_tool.h"
#include "system/battle/battle_setup.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_world_tournament.h"
#include "system/ui/ui_word_set.h"
#include "tournament/battle_subway/battle_subway_script.h"
#include "tournament/world_tournament/world_tournament.h"

// The Pokémon World Tournament's rounds, opponents and battles, in overlay 134, which names this file

// The stadium's list of the player's Pokémon, which the script shows while the player picks which of them to send
struct WorldTournamentPartyList {
    FieldScriptEnv *env;
    WorldTournamentSystem *sys;
    MoneyWindow *window;
    FieldMessageBG *messageBGSystem;
    MessageData *messageData;
    WordSet *wordSet;
    StringBuf *mainStringBuf;
    StringBuf *altStringBuf;
};

// The header of a file of a Trainer's Pokémon in the Battle Subway's arc
typedef struct {
    u16 unk0;
    u16 count;
    u16 files[];
} WorldTournamentTrainerFile;

// The message of the Trainers' lines that each of the 78 Trainers' sets starts at, for the tournaments 12 and 13
// and for the others
static const u16 sTrainerLines[78][2] = {
    { 0x000, 0x270 }, { 0x008, 0x278 }, { 0x010, 0x280 }, { 0x018, 0x288 }, { 0x020, 0x290 }, { 0x028, 0x298 },
    { 0x030, 0x2a0 }, { 0x038, 0x2a8 }, { 0x040, 0x2b0 }, { 0x048, 0x2b8 }, { 0x050, 0x2c0 }, { 0x058, 0x2c8 },
    { 0x060, 0x2d0 }, { 0x068, 0x2d8 }, { 0x070, 0x070 }, { 0x078, 0x078 }, { 0x080, 0x080 }, { 0x088, 0x088 },
    { 0x090, 0x090 }, { 0x098, 0x098 }, { 0x0a0, 0x2e0 }, { 0x0a8, 0x2e8 }, { 0x0b0, 0x2f0 }, { 0x0b8, 0x2f8 },
    { 0x0c0, 0x300 }, { 0x0c8, 0x308 }, { 0x0d0, 0x310 }, { 0x0d8, 0x318 }, { 0x0e0, 0x320 }, { 0x0e8, 0x328 },
    { 0x0f0, 0x330 }, { 0x0f8, 0x338 }, { 0x100, 0x340 }, { 0x108, 0x348 }, { 0x110, 0x350 }, { 0x118, 0x358 },
    { 0x120, 0x360 }, { 0x128, 0x368 }, { 0x130, 0x370 }, { 0x138, 0x378 }, { 0x140, 0x380 }, { 0x148, 0x388 },
    { 0x150, 0x390 }, { 0x158, 0x398 }, { 0x160, 0x3a0 }, { 0x168, 0x3a8 }, { 0x170, 0x3b0 }, { 0x178, 0x3b8 },
    { 0x180, 0x3c0 }, { 0x188, 0x3c8 }, { 0x190, 0x3d0 }, { 0x198, 0x3d8 }, { 0x1a0, 0x3e0 }, { 0x3e8, 0x3e8 },
    { 0x3e8, 0x3e8 }, { 0x1b8, 0x1b8 }, { 0x1c0, 0x1c0 }, { 0x1c8, 0x1c8 }, { 0x1d0, 0x1d0 }, { 0x1d8, 0x1d8 },
    { 0x1e0, 0x1e0 }, { 0x1e8, 0x1e8 }, { 0x1f0, 0x1f0 }, { 0x1f8, 0x1f8 }, { 0x200, 0x200 }, { 0x208, 0x208 },
    { 0x210, 0x210 }, { 0x218, 0x218 }, { 0x220, 0x220 }, { 0x228, 0x228 }, { 0x230, 0x230 }, { 0x238, 0x238 },
    { 0x240, 0x240 }, { 0x248, 0x248 }, { 0x250, 0x250 }, { 0x258, 0x258 }, { 0x260, 0x260 }, { 0x268, 0x268 },
};

static BOOL WorldTournamentBattle_IsDownloadedPokemonUsed(const WorldTournamentDownloadedPokemon *pkm);
static void WorldTournamentBattle_MakePartyPkm(PartyPkm *pkm, const WorldTournamentDownloadedPokemon *src,
                                               HeapID heapId);
static void WorldTournamentBattle_MakeDownloadedParty(PokemonParty *party, WorldTournamentDownloadNetData *download,
                                                      u32 round, u32 count, HeapID heapId);
static int WorldTournamentBattle_GetRivalTrainerId(GameSystem *gsys);
static void WorldTournamentBattle_MakeTournamentPokemon(BSubwayPokemon *dest, u32 tournament,
                                                        WorldTournamentEntrant *entrant, u8 count, HeapID heapId);
static void WorldTournamentBattle_MakeTournamentParty(PokemonParty *party, WorldTournamentEntrant *entrant,
                                                      u32 tournament, u8 count, HeapID heapId);
static void WorldTournamentBattle_SetBattleTrainer(BattleSetupTrainer *trainer, const WorldTournamentEntrant *entrant);
static int WorldTournamentBattle_CountRemainingPokemon(PokemonParty *party, const u8 *slots);
static u8 WorldTournamentBattle_GetRoundSlot(u32 round);
static void WorldTournamentBattle_SetRoundRemaining(WorldTournamentSystem *sys, u32 round, u8 remaining);
static void WorldTournamentBattle_GetBattleMusic(WorldTournamentSystem *sys, u16 *bgm, u16 *windowBgm);
static void WorldTournamentBattle_LoadTrainerLine(StringBuf *stringBuffer, HeapID heapId, u32 tournament,
                                                  WorldTournamentEntrant *entrant, u32 index);
static u16 *WorldTournamentBattle_GetDownloadedLine(WorldTournamentSystem *sys, u8 round, u32 index, u16 *messageSet);

// Swaps the Pokémon that the player and the opponent have picked, in the rounds that the script decides
void WorldTournamentBattle_SwapPickedPokemon(WorldTournamentSystem *sys) {
    HeapID heapId = HEAPID_TAIL(sys->heapId);
    PartyPkm *tmp = GFL_HeapAllocate(heapId, PokemonParty_GetPkmRawSize(), FALSE, "wbt_battle.c", 251);
    PartyPkm *first = PokemonParty_GetPkm(sys->playerParty, sys->picks[WORLD_TOURNAMENT_PICK_PLAYER_FIRST]);
    PartyPkm *second = PokemonParty_GetPkm(sys->opponentParty, sys->picks[WORLD_TOURNAMENT_PICK_OPPONENT_FIRST]);

    copyPartyPkm(first, tmp);
    copyPartyPkm(second, first);
    copyPartyPkm(tmp, second);
    if (sys->style == WORLD_TOURNAMENT_STYLE_TRIPLE) {
        first = PokemonParty_GetPkm(sys->playerParty, sys->picks[WORLD_TOURNAMENT_PICK_PLAYER_SECOND]);
        second = PokemonParty_GetPkm(sys->opponentParty, sys->picks[WORLD_TOURNAMENT_PICK_OPPONENT_SECOND]);
        copyPartyPkm(first, tmp);
        copyPartyPkm(second, first);
        copyPartyPkm(tmp, second);
    }
    GFL_HeapFree(tmp);
}

#define WORLD_TOURNAMENT_PICK_NONE 0xff

void WorldTournamentBattle_ResetPicks(WorldTournamentSystem *sys) {
    PokemonParty_Copy(sys->initialParty, sys->playerParty);
    sys->picks[WORLD_TOURNAMENT_PICK_PLAYER_FIRST] = GFL_RandomLC(WorldTournamentSystem_GetEntryCount(sys));
    sys->picks[WORLD_TOURNAMENT_PICK_PLAYER_SECOND] = WORLD_TOURNAMENT_PICK_NONE;
    sys->picks[WORLD_TOURNAMENT_PICK_OPPONENT_FIRST] = WORLD_TOURNAMENT_PICK_NONE;
    sys->picks[WORLD_TOURNAMENT_PICK_OPPONENT_SECOND] = WORLD_TOURNAMENT_PICK_NONE;
}

void WorldTournamentBattle_SetPick(WorldTournamentSystem *sys, u32 index, u8 value) {
    sys->picks[index] = value;
}

void WorldTournamentBattle_RandomPick(WorldTournamentSystem *sys, u32 index) {
    u32 count = WorldTournamentSystem_GetEntryCount(sys);
    u8 value;

    switch (index) {
    case WORLD_TOURNAMENT_PICK_PLAYER_FIRST:
    case WORLD_TOURNAMENT_PICK_OPPONENT_FIRST:
        value = GFL_RandomLC(count);
        break;
    case WORLD_TOURNAMENT_PICK_PLAYER_SECOND:
        value = GFL_RandomLC(count - 1);
        if (value >= sys->picks[WORLD_TOURNAMENT_PICK_PLAYER_FIRST]) {
            value = value + 1;
        }
        break;
    case WORLD_TOURNAMENT_PICK_OPPONENT_SECOND:
        value = GFL_RandomLC(count - 1);
        if (value >= sys->picks[WORLD_TOURNAMENT_PICK_OPPONENT_FIRST]) {
            value = value + 1;
        }
        break;
    }
    WorldTournamentBattle_SetPick(sys, index, value);
}

u8 WorldTournamentBattle_GetPick(WorldTournamentSystem *sys, u32 index) {
    return sys->picks[index];
}

WorldTournamentPartyList *WorldTournamentBattle_CreatePartyList(FieldScriptEnv *env, WorldTournamentSystem *sys) {
    ScriptWork *scriptWork = FieldScriptEnv_GetScriptWork(env);
    WorldTournamentPartyList *list =
        GFL_HeapAllocate(FieldScriptEnv_GetHeapID(env), sizeof(WorldTournamentPartyList), TRUE, "wbt_battle.c", 387);

    list->env = env;
    list->sys = sys;
    list->messageBGSystem = FieldScriptEnv_GetMessageBGSystem(env);
    list->messageData = GetFieldScriptMessageData(env);
    list->wordSet = ScriptWork_GetWordSet(scriptWork);
    list->mainStringBuf = ScriptWork_GetMainStringBuf(scriptWork);
    list->altStringBuf = ScriptWork_GetAltStringBuf(scriptWork);
    return list;
}

// Shows the player's Pokémon, with those already picked in a different message
void WorldTournamentBattle_ShowPartyList(WorldTournamentPartyList *list) {
    PokemonParty *party = WorldTournamentSystem_GetPlayerParty(list->sys);
    u16 size = PokemonParty_GetPkmCount(party) * 14;
    int count;
    int picked1, picked2;
    int i;

    list->window =
        FieldMessageBG_CreateMoneyWindow(list->messageBGSystem, list->messageData, 1, 7, 11, ((size + 7) & ~7) / 8);
    count = WorldTournamentSystem_GetEntryCount(list->sys);
    picked1 = WorldTournamentBattle_GetPick(list->sys, WORLD_TOURNAMENT_PICK_PLAYER_FIRST);
    picked2 = WorldTournamentBattle_GetPick(list->sys, WORLD_TOURNAMENT_PICK_PLAYER_SECOND);
    for (i = 0; i < count; i++) {
        u16 message = 54;
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        if (i == picked1 || i == picked2) {
            message = 55;
        }
        GFL_MessageDataLoadStringBuffer(list->messageData, message, list->altStringBuf);
        setPartyPokemonSpeciesNameToStringBuffer(list->wordSet, 0, pkm);
        GFL_WordSetFormatStringBuffer(list->wordSet, list->mainStringBuf, list->altStringBuf);
        MessageBGPrinter_MessageWindowPrintString(list->window, 0, 14 * i, list->mainStringBuf);
    }
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(MessageBGPrinter_GetMessageWindowBmpWindow(list->window)));
}

void WorldTournamentBattle_ClosePartyList(WorldTournamentPartyList *list) {
    MessageBGPrinter_ClearMessageWindow(list->window);
    MessageBGPrinter_DeleteMessageWindow(list->window);
    GFL_BGSystemLoadScript(1);
}

void WorldTournamentBattle_FreePartyList(WorldTournamentPartyList *work) {
    GFL_HeapFree(work);
}

static BOOL WorldTournamentBattle_IsDownloadedPokemonUsed(const WorldTournamentDownloadedPokemon *pkm) {
    if (pkm->species == 0 || pkm->level == 0) {
        return FALSE;
    }
    return TRUE;
}

// Makes a party Pokémon of a Pokémon of a downloaded tournament
static void WorldTournamentBattle_MakePartyPkm(PartyPkm *pkm, const WorldTournamentDownloadedPokemon *src,
                                               HeapID heapId) {
    u8 ability = src->ability;
    u32 ability1 = PML_PersonalGetParamSingle(src->species, src->form, PERSONAL_ABILITY_1);
    u32 ability2 = PML_PersonalGetParamSingle(src->species, src->form, PERSONAL_ABILITY_2);
    u32 hiddenAbility = PML_PersonalGetParamSingle(src->species, src->form, PERSONAL_ABILITY_HIDDEN);
    u32 abilityIndex;
    u32 id;
    u32 pid;
    StringBuf *nickname;
    int i;

    if (ability == ability1) {
        abilityIndex = 0;
    } else if (ability == ability2) {
        abilityIndex = 1;
    } else if (ability == hiddenAbility) {
        abilityIndex = 0;
    } else {
        abilityIndex = 0;
        ability = ability1;
    }
    PokemonParty_ClearPkm(pkm);
    id = GFL_RandomLC(0);
    pid = PML_GenPID(id, src->species, src->form, src->ivs.sex, abilityIndex, src->shiny);
    PokemonParty_CreatePkm(pkm, src->species, src->level, id, PKM_IVS_RANDOM, pid);
    PokemonParty_ChangeForme(pkm, src->form);
    if (ability == hiddenAbility) {
        PokemonParty_SetHiddenAbil(pkm, src->species, src->form);
    }
    PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, src->item);
    for (i = 0; i < 4; i++) {
        u8 pp;

        PokemonParty_SetParam(pkm, PKM_PARAM_MOVE1 + i, src->moves[i]);
        PokemonParty_SetParam(pkm, PKM_PARAM_MOVE1_PP_UP + i, (u8)((src->ppUps >> (i * 2)) & 3));
        pp = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1_MAX_PP + i, NULL);
        PokemonParty_SetParam(pkm, PKM_PARAM_MOVE1_PP + i, pp);
    }
    PokemonParty_SetParam(pkm, PKM_PARAM_IV_HP, src->ivs.hp);
    PokemonParty_SetParam(pkm, PKM_PARAM_IV_ATTACK, src->ivs.attack);
    PokemonParty_SetParam(pkm, PKM_PARAM_IV_DEFENSE, src->ivs.defense);
    PokemonParty_SetParam(pkm, PKM_PARAM_IV_SPEED, src->ivs.speed);
    PokemonParty_SetParam(pkm, PKM_PARAM_IV_SP_ATTACK, src->ivs.specialAttack);
    PokemonParty_SetParam(pkm, PKM_PARAM_IV_SP_DEFENSE, src->ivs.specialDefense);
    PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP, src->evs[0]);
    PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 1, src->evs[1]);
    PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 2, src->evs[2]);
    PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 3, src->evs[3]);
    PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 4, src->evs[4]);
    PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP + 5, src->evs[5]);
    PokemonParty_SetParam(pkm, PKM_PARAM_HAPPINESS, src->happiness);
    PokemonParty_SetNature(pkm, src->nature);
    nickname = GFL_StringBufCreate(11, heapId);
    GFL_StringBufLoadFixedString(nickname, src->nickname, 11);
    PokemonParty_SetParam(pkm, PKM_PARAM_NICKNAME, (u32)nickname);
    GFL_StringBufFree(nickname);
    PokemonParty_SetParam(pkm, PKM_PARAM_POKEBALL, src->ball);
    PokemonParty_RecalcStats(pkm);
}

static inline WorldTournamentDownloadedPokemon *
WorldTournamentDownloadNet_GetPokemon(WorldTournamentDownloadNetData *download, u8 round, u8 index) {
    return &download->trainers[round].pokemon[index];
}

// Makes a party of the Pokémon of a downloaded tournament's Trainer, in a random order
static void WorldTournamentBattle_MakeDownloadedParty(PokemonParty *party, WorldTournamentDownloadNetData *download,
                                                      u32 round, u32 count, HeapID heapId) {
    WorldTournamentDownloadedPokemon *used[6];
    int i;
    int usedCount = 0;
    int limit = download->rules.maxCount;
    PartyPkm *pkm;

    MI_CpuClear32(used, sizeof(used));
    for (i = 0; i < 6; i++) {
        WorldTournamentDownloadedPokemon *candidate = WorldTournamentDownloadNet_GetPokemon(download, round, i);

        if (WorldTournamentBattle_IsDownloadedPokemonUsed(candidate)) {
            used[usedCount] = candidate;
            usedCount++;
        }
    }
    if (usedCount < limit) {
        limit = usedCount;
    }
    while (usedCount != 0) {
        int pick = GFL_RandomLC(usedCount);
        WorldTournamentDownloadedPokemon *swap;

        usedCount--;
        swap = used[pick];
        used[pick] = used[usedCount];
        used[usedCount] = swap;
    }
    PokemonParty_InitCore(party, 6);
    pkm = GFL_HeapAllocate(HEAPID_TAIL(heapId), PokemonParty_GetPkmRawSize(), FALSE, "wbt_battle.c", 631);
    for (i = 0; i < limit; i++) {
        WorldTournamentDownloadedPokemon *candidate = used[i];

        if (WorldTournamentBattle_IsDownloadedPokemonUsed(candidate)) {
            WorldTournamentBattle_MakePartyPkm(pkm, candidate, heapId);
            PokemonParty_AddPkm(party, pkm);
        }
    }
    GFL_HeapFree(pkm);
}

// The rival whom the player battles in the tournament, by the starter that the player picked
static int WorldTournamentBattle_GetRivalTrainerId(GameSystem *gsys) {
    u16 *starter = EventWork_GetWorkPtr(GameData_GetEventWork(GSYS_GetGameData(gsys)), EVENT_WORK_STARTER);

    switch (*starter) {
    case 0:
    default:
        return TRAINER_RIVAL_7;
    case 1:
        return TRAINER_RIVAL_8;
    case 2:
        return TRAINER_RIVAL_9;
    }
}

// Makes the Pokémon that a Trainer of the tournament enters with. A Trainer with the flag first has one Pokémon of
// the tournament's special file, and the rest are picked at random from the files, as the filter allows
static void WorldTournamentBattle_MakeTournamentPokemon(BSubwayPokemon *dest, u32 tournament,
                                                        WorldTournamentEntrant *entrant, u8 count, HeapID heapId) {
    WorldTournamentTrainerFile *trainerFile;
    u8 iv = WorldTournamentEntrant_GetIv(entrant);
    u8 trainer = WorldTournamentEntrant_GetTrainerId(entrant);
    u32 arc = WorldTournamentTournament_GetTrainerArc(tournament);
    WorldTournamentPartyFilter *filter = WorldTournamentPartyFilter_Create(heapId, tournament);
    u16 files[6];
    int i;

    if (WorldTournamentEntrant_HasSpecialPokemon(entrant) == TRUE) {
        u16 file;

        trainerFile = BattleInst_LoadTrainerData(arc, trainer, heapId);
        file = trainerFile->files[0];
        BattleInst_MakeRomPokemon(dest, arc + 2, file, trainer, 0, iv, 0, FALSE, heapId);
        WorldTournamentPartyFilter_AddSpecies(filter, dest->species);
        WorldTournamentPartyFilter_AddItem(filter, dest->item);
        WorldTournamentPartyFilter_AddFile(filter, file);
        count--;
        dest++;
        GFL_HeapFree(trainerFile);
    }
    MI_CpuClear16(files, sizeof(files));
    trainerFile = BattleInst_LoadTrainerData(arc + 1, trainer, heapId);
    WorldTournamentParty_PickFiles(files, filter, heapId, trainerFile->count, trainerFile->files, arc + 2, count, NULL);
    for (i = 0; i < count; i++) {
        BattleInst_MakeRomPokemon(&dest[i], arc + 2, files[i], trainer, 0, iv, i, FALSE, heapId);
    }
    GFL_HeapFree(trainerFile);
    WorldTournamentPartyFilter_Free(filter);
}

// Makes a party of a Trainer of the tournament
static void WorldTournamentBattle_MakeTournamentParty(PokemonParty *party, WorldTournamentEntrant *entrant,
                                                      u32 tournament, u8 count, HeapID heapId) {
    BSubwayPokemon *pokemon =
        GFL_HeapAllocate(HEAPID_TAIL(heapId), 6 * sizeof(BSubwayPokemon), FALSE, "wbt_battle.c", 769);

    WorldTournamentBattle_MakeTournamentPokemon(pokemon, tournament, entrant, count, heapId);
    BattleInst_MakeParty(party, pokemon, 50, count, heapId);
    GFL_HeapFree(pokemon);
}

// Makes the party of the player's opponent
void WorldTournamentBattle_MakeOpponentParty(WorldTournamentSystem *sys, GameSystem *gsys,
                                             const WorldTournamentEntrant *opponent) {
    HeapID heapId = HEAPID_TAIL(sys->heapId);
    u32 count = WorldTournamentSystem_GetEntryCount(sys);

    switch (opponent->kind) {
    case WORLD_TOURNAMENT_ENTRANT_KIND_TABLE:
        if (opponent->trainerClass == TRAINER_CLASS_PKMN_TRAINER_RIVAL) {
            TrainerUtil_LoadParty(WorldTournamentBattle_GetRivalTrainerId(gsys), sys->opponentParty, heapId);
            return;
        }
        // The getters of wbt_system.c that this reaches don't take a const entrant
        WorldTournamentBattle_MakeTournamentParty(sys->opponentParty, (WorldTournamentEntrant *)opponent,
                                                  WorldTournamentSystem_GetTournament(sys), count, heapId);
        return;
    case WORLD_TOURNAMENT_ENTRANT_KIND_DOWNLOADED:
    case WORLD_TOURNAMENT_ENTRANT_KIND_DOWNLOADED_TABLE:
        WorldTournamentBattle_MakeDownloadedParty(sys->opponentParty, &sys->download, opponent->downloadedRound, count,
                                                  heapId);
        break;
    case WORLD_TOURNAMENT_ENTRANT_KIND_PLAYER:
        break;
    }
}

static void WorldTournamentBattle_SetBattleTrainer(BattleSetupTrainer *trainer, const WorldTournamentEntrant *entrant) {
    u32 aiFlags = 0;
    u32 flags = entrant->aiBits;

    aiFlags |= flags & 7;
    if (flags & 8) {
        aiFlags |= 0x80;
    }
    trainer->trainerId = 0x800 + entrant->trainerId;
    trainer->aiFlags = aiFlags;
    trainer->trainerClass = entrant->trainerClass;
    WorldTournamentEntrant_GetName(entrant, trainer->name);
    MI_CpuClear16(trainer->items, sizeof(trainer->items));
    EasyChatData_Clear(&trainer->windowWords);
    EasyChatData_Clear(&trainer->loseWords);
}

// The two lines that the opponent says in the battle
static inline void BattleSetup_SetLines(BattleSetup *setup, StringBuf *loseMessage, StringBuf *windowMessage) {
    setup->trainerLoseMessage = loseMessage;
    setup->trainerWinMessage = windowMessage;
}

// The battle of the current round
BattleSetup *WorldTournamentBattle_SetupBattle(WorldTournamentSystem *sys, GameSystem *gsys) {
    u32 mode = WorldTournamentStyle_GetBattleMode(WorldTournamentSystem_GetStyle(sys));
    WorldTournamentEntrant *opponent = WorldTournamentBattle_GetOpponent(sys);
    BattleSetup *setup = BattleSetup_SetTrainerRental(gsys, sys->playerParty, mode);

    if (WorldTournamentSystem_GetTournament(sys) != WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL_FIRST) {
        PokemonRegulation_ApplyLevelToParty(WorldTournamentSystem_GetRegulation(sys), setup->party[0]);
    }
    WorldTournamentBattle_SetBattleTrainer(setup->trainers[1], opponent);
    PokemonParty_Copy(sys->opponentParty, setup->party[1]);
    PokemonRegulation_ApplyLevelToParty(WorldTournamentSystem_GetRegulation(sys), setup->party[1]);
    setup->trainerNames[1] = opponent->className;
    sys->trainerLoseMessage = GFL_StringBufCreate(0x130, sys->heapId);
    sys->trainerWinMessage = GFL_StringBufCreate(0x130, sys->heapId);
    WorldTournamentBattle_LoadOpponentLine(sys, WORLD_TOURNAMENT_TRAINER_LINE_DEFEAT, sys->trainerLoseMessage);
    WorldTournamentBattle_LoadOpponentLine(sys, WORLD_TOURNAMENT_TRAINER_LINE_VICTORY, sys->trainerWinMessage);
    BattleSetup_SetLines(setup, sys->trainerLoseMessage, sys->trainerWinMessage);
    WorldTournamentBattle_GetBattleMusic(sys, &setup->fieldSituation.bgm, &setup->fieldSituation.windowBgm);
    if (WorldTournamentSystem_GetTournament(sys) == WORLD_TOURNAMENT_TOURNAMENT_DOWNLOADED &&
        sys->download.rules.isWcs == TRUE) {
        setup->fieldSituation.env.bgType = 0x12;
        setup->fieldSituation.env.terrain = 0xe;
    } else {
        setup->fieldSituation.env.bgType = 0x13;
        setup->fieldSituation.env.terrain = 0xe;
        if (WorldTournamentSystem_GetRound(sys) == WORLD_TOURNAMENT_ROUND_FINAL) {
            setup->alternateFieldVariant = TRUE;
        }
    }
    return setup;
}

void WorldTournamentBattle_FreeBattle(WorldTournamentSystem *sys, BattleSetup *setup) {
    if (sys->trainerLoseMessage != NULL) {
        GFL_StringBufFree(sys->trainerLoseMessage);
    }
    if (sys->trainerWinMessage != NULL) {
        GFL_StringBufFree(sys->trainerWinMessage);
    }
    BattleSetup_Free(setup);
}

// How many of the party's Pokémon the battle left standing, out of those it started with
static int WorldTournamentBattle_CountRemainingPokemon(PokemonParty *party, const u8 *slots) {
    int fainted = 0;
    int i;

    for (i = 0; i < 6; i++) {
        if (slots[i] == COMM_BATTLE_DEMO_POKEMON_FAINTED) {
            fainted++;
        }
    }
    return PokemonParty_GetPkmCount(party) - fainted;
}

// Which of the three results a round of the tournament keeps
static u8 WorldTournamentBattle_GetRoundSlot(u32 round) {
    u32 slot = 0;

    switch (round) {
    case WORLD_TOURNAMENT_ROUND_FIRST:
        slot = 2;
        break;
    case WORLD_TOURNAMENT_ROUND_SEMIFINAL:
        slot = 1;
        break;
    case WORLD_TOURNAMENT_ROUND_FINAL:
        break;
    }
    return slot;
}

u8 WorldTournamentBattle_GetRoundRemaining(WorldTournamentSystem *sys, u16 round) {
    return sys->roundRemaining[WorldTournamentBattle_GetRoundSlot(round)];
}

static void WorldTournamentBattle_SetRoundRemaining(WorldTournamentSystem *sys, u32 round, u8 remaining) {
    sys->roundRemaining[WorldTournamentBattle_GetRoundSlot(round)] = remaining;
}

// Ends the battle: records its result, and the Trainer beaten, and whether the player may go on
void WorldTournamentBattle_EndBattle(WorldTournamentSystem *sys, GameData *gameData, BattleSetup *setup) {
    u16 *resultVar = WorldTournamentSystem_GetResultVar(sys);
    u32 result = GameData_GetLastBattleResult(gameData);
    WorldTournamentEntrant *opponent;
    void *save;
    u8 i;

    WorldTournamentBattle_CountRemainingPokemon(setup->party[1], setup->monStatus[1]);
    WorldTournamentBattle_SetRoundRemaining(
        sys, sys->round, WorldTournamentBattle_CountRemainingPokemon(setup->party[0], setup->monStatus[0]));
    switch (result) {
    case BATTLE_RESULT_DEFEAT:
    case BATTLE_RESULT_VICTORY:
    case BATTLE_RESULT_DRAW:
        break;
    case BATTLE_RESULT_FLEE:
    default:
        result = BATTLE_RESULT_DEFEAT;
        break;
    }
    opponent = WorldTournamentBattle_GetOpponent(sys);
    save = GameData_GetWorldTournamentSave(gameData);
    if (sys->tournament != WORLD_TOURNAMENT_TOURNAMENT_DOWNLOADED && opponent->trainerId < 54) {
        u8 slot = WorldTournamentBattle_GetRoundSlot(sys->round);

        if (opponent->trainerId == 53) {
            WorldTournamentSave_SetSlot(save, slot, 0xff);
        } else {
            WorldTournamentSave_SetSlot(save, slot, opponent->trainerId);
        }
        WorldTournamentSave_SetTrainerBeaten(save, opponent->trainerId);
    } else if (sys->tournament == WORLD_TOURNAMENT_TOURNAMENT_DRIFTVEIL_FIRST && opponent->trainerId == 56) {
        WorldTournamentSave_SetTrainerBeaten(save, 0);
    }
    if (result == BATTLE_RESULT_DEFEAT || sys->clearOpponentSlots == TRUE) {
        for (i = 0; i < 3; i++) {
            WorldTournamentSave_SetSlot(save, i, 0xff);
        }
    }
    *resultVar = result;
}

// The player's opponent in the current round
WorldTournamentEntrant *WorldTournamentBattle_GetOpponent(WorldTournamentSystem *sys) {
    return WorldTournamentSystem_GetEntrant(sys, WorldTournamentSystem_GetOpponentSeat(sys));
}

u32 WorldTournamentBattle_GetOpponentFlag(WorldTournamentSystem *sys) {
    return WorldTournamentBattle_GetOpponent(sys)->gender;
}

u16 WorldTournamentBattle_GetOpponentObjCode(WorldTournamentSystem *sys) {
    return WorldTournamentBattle_GetOpponent(sys)->objCode;
}

void WorldTournamentBattle_GetOpponentName(WorldTournamentSystem *sys, StringBuf *stringBuffer) {
    WorldTournamentEntrant_GetName(WorldTournamentBattle_GetOpponent(sys), stringBuffer);
}

// The music of the battle against the opponent, and of winning it
static void WorldTournamentBattle_GetBattleMusic(WorldTournamentSystem *sys, u16 *bgm, u16 *windowBgm) {
    WorldTournamentEntrant *opponent = WorldTournamentBattle_GetOpponent(sys);
    u32 kind = WorldTournamentEntrant_GetKind(opponent);
    WorldTournamentTrainer trainer;

    if (sys->tournament == WORLD_TOURNAMENT_TOURNAMENT_DOWNLOADED && sys->download.rules.isWcs != 0) {
        *bgm = SEQ_BGM_VS_WCS;
        *windowBgm = SEQ_BGM_WIN5;
        return;
    }
    switch (kind) {
    case WORLD_TOURNAMENT_ENTRANT_KIND_DOWNLOADED:
    default:
        *bgm = SEQ_BGM_VS_WBT;
        *windowBgm = SEQ_BGM_WIN_WBT;
        return;
    case WORLD_TOURNAMENT_ENTRANT_KIND_TABLE:
    case WORLD_TOURNAMENT_ENTRANT_KIND_DOWNLOADED_TABLE:
        WorldTournamentTrainers_Get(sys->trainers, opponent->trainerId, &trainer);
        *bgm = trainer.bgm;
        *windowBgm = trainer.windowBgm;
        if (sys->round == WORLD_TOURNAMENT_ROUND_FINAL && sys->tournament != WORLD_TOURNAMENT_TOURNAMENT_CHAMPIONS) {
            *bgm = SEQ_BGM_VS_WBT;
            *windowBgm = SEQ_BGM_WIN_WBT;
        }
        break;
    }
}

// Loads the line of the Trainer's set of lines, which the tournament decides the version of
static void WorldTournamentBattle_LoadTrainerLine(StringBuf *stringBuffer, HeapID heapId, u32 tournament,
                                                  WorldTournamentEntrant *entrant, u32 index) {
    u32 trainer;
    u32 version = 0;
    MessageData *messageData;
    u16 message;

    if (tournament - WORLD_TOURNAMENT_TOURNAMENT_RENTAL <= 1) {
        version = 1;
    }
    trainer = WorldTournamentEntrant_GetTrainerId(entrant);
    if (trainer >= 78) {
        trainer = 0;
    }
    messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_TRAINER_MESSAGES, heapId);
    message = sTrainerLines[trainer][version] + index;
    GFL_MessageDataLoadStringBuffer(messageData, message, stringBuffer);
    GFL_MessageDataFree(messageData);
}

// A line of a downloaded tournament's Trainer, and which set of messages it is of unless it is written out
static u16 *WorldTournamentBattle_GetDownloadedLine(WorldTournamentSystem *sys, u8 round, u32 index, u16 *messageSet) {
    WorldTournamentDownloadedTrainer *trainer = &sys->download.trainers[round];
    u16 *line = NULL;

    *messageSet = 1;
    switch (index) {
    case WORLD_TOURNAMENT_TRAINER_LINE_FIRST_ROUND:
    case WORLD_TOURNAMENT_TRAINER_LINE_SECOND_ROUND:
    case WORLD_TOURNAMENT_TRAINER_LINE_FINAL_ROUND:
        *messageSet = trainer->messageSets[0];
        line = trainer->lines[0];
        break;
    case WORLD_TOURNAMENT_TRAINER_LINE_DEFEAT:
        *messageSet = trainer->messageSets[3];
        break;
    case WORLD_TOURNAMENT_TRAINER_LINE_VICTORY:
        *messageSet = trainer->messageSets[4];
        break;
    case WORLD_TOURNAMENT_TRAINER_LINE_AFTER_DEFEAT:
        *messageSet = trainer->messageSets[1];
        line = trainer->lines[1];
        break;
    case WORLD_TOURNAMENT_TRAINER_LINE_AFTER_VICTORY:
        *messageSet = trainer->messageSets[2];
        line = trainer->lines[2];
        break;
    case WORLD_TOURNAMENT_TRAINER_LINE_INTRODUCTION:
        *messageSet = trainer->messageSets[5];
        line = trainer->lines[3];
        break;
    }
    if (*messageSet == 0 && line == NULL) {
        *messageSet = 1;
    }
    return line;
}

// The opponent's line of the kind: the Trainers say 8 kinds, and the ones that the tournament's Trainers have
// written, or chosen from the messages of the sets
void WorldTournamentBattle_LoadOpponentLine(WorldTournamentSystem *sys, int index, StringBuf *stringBuffer) {
    HeapID heapId = sys->heapId;
    WorldTournamentEntrant *opponent = WorldTournamentBattle_GetOpponent(sys);
    u32 kind = WorldTournamentEntrant_GetKind(opponent);

    if (index >= WORLD_TOURNAMENT_TRAINER_LINE_COUNT) {
        return;
    }
    switch (kind) {
    case WORLD_TOURNAMENT_ENTRANT_KIND_TABLE:
    default:
        WorldTournamentBattle_LoadTrainerLine(stringBuffer, heapId, sys->tournament, opponent, index);
        return;
    case WORLD_TOURNAMENT_ENTRANT_KIND_DOWNLOADED_TABLE: {
        u32 round = WorldTournamentEntrant_GetDownloadedRound(opponent);
        u16 messageSet = 1;
        u16 *line = WorldTournamentBattle_GetDownloadedLine(sys, round, index, &messageSet);

        if (messageSet == 0) {
            GFL_StringBufLoadFixedString(stringBuffer, line, 0x4a);
        } else {
            WorldTournamentBattle_LoadTrainerLine(stringBuffer, heapId, sys->tournament, opponent, index);
        }
        return;
    }
    case WORLD_TOURNAMENT_ENTRANT_KIND_DOWNLOADED: {
        u32 round = WorldTournamentEntrant_GetDownloadedRound(opponent);
        u16 messageSet = 1;
        u32 set;
        u16 *line = WorldTournamentBattle_GetDownloadedLine(sys, round, index, &messageSet);
        set = messageSet;
        if (set == 0) {
            GFL_StringBufLoadFixedString(stringBuffer, line, 0x4a);
        } else {
            MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE,
                                                                 TEXT_BANK_WORLD_TOURNAMENT_TRAINER_MESSAGES_2, heapId);

            GFL_MessageDataLoadStringBuffer(messageData, (u16)((set - 1) * WORLD_TOURNAMENT_TRAINER_LINE_COUNT + index),
                                            stringBuffer);
            GFL_MessageDataFree(messageData);
        }
        return;
    }
    }
}
