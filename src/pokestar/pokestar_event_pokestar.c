// The ROM names this file event_pokewood.c.
// Pokéstar Studios' (Pokewood's) field events: filming a movie against its cast, watching a recorded or downloaded
// one, and the small events that put up the screens of overlays 321 to 325. The name is the ROM's own, from
// GFL_HeapAllocate's file argument.
// Function and data names are our own: swan names none of this overlay.
#include "types.h"
#include "app/battle_recorder/battle_recorder_tool.h"
#include "battle/battle_proc.h"
#include "battle/battle_result.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/battle_bgs.h"
#include "constants/flags.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/map/map.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_met_data.h"
#include "pml/pml_pokemon_party.h"
#include "pokestar/pokestar_count.h"
#include "pokestar/pokestar_event_pokestar.h"
#include "pokestar/pokestar_system.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_config.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_event_work.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_pokestar.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_event_sound.h"
#include "system/sound/sound_field_sound.h"
#include "system/sound/sound_system.h"
#include "text/system/pokewood_cast_names.h"

// The kinds of movie event, in PokestarMovieParam's kind
enum {
    POKESTAR_KIND_FILM = 1,
    POKESTAR_KIND_WATCH,
};

// The slot of the movie that is still in the Pokewood block, the one just filmed
#define POKESTAR_BLOCK_SLOT 8

// The script result when the movie picker is cancelled, separate from the book's signed result
#define POKESTAR_PICKER_CANCEL 41

// The species of the Pokéstar-only cast, which have their names in the movie text bank from this message on, offset
// by POKESTAR_CAST_MESSAGE_OFFSET
#define POKESTAR_CAST_SPECIES_FIRST 652
#define POKESTAR_CAST_SPECIES_LAST 683
#define POKESTAR_CAST_MESSAGE_OFFSET 488

// The cast of a movie: the players' and the opponents' lists in one arc file
typedef struct {
    s16 species;
    // The species the Pokémon is shown as. The Pokéstar-only cast has its own
    s16 shownSpecies;
    u16 level;
    u16 form;
    s16 sex;
    s16 nature;
    s16 ability;
    s16 heldItem;
    u16 moves[4];
    struct {
        s16 iv;
        s16 ev;
    } stats[6];
} PokestarCastMember;

typedef struct {
    // How many Pokémon each side has: the player's side, then the opponent's. The members follow in that order
    s16 count[2];
    PokestarCastMember members[1];
} PokestarCastFile;

// A movie's data in arc 269, of which only these fields matter here
typedef struct {
    u8 unk0[0x18];
    // The trainer class of each side's trainer, for each sex of the player: the side that films, then the one that
    // watches
    s16 trainerClass[4];
    u8 unk20[2];
    s16 recordedTrainerClass;
    u8 unk24[2];
    s16 bgm;
    s16 hitEndingBgm;
    s16 flopEndingBgm;
    s16 strangeEndingBgm;
} PokestarMovieFile;

// What GameEvent_CreateOverlayDelegate hands the events that run a movie, which also is their data
typedef struct {
    GameSystem *gsys;
    u8 kind;
    // The movie to film
    u8 movie;
    // The slot of the movie to watch
    u32 slot;
    u16 heapId;
    PokestarTitleParam title;
    PokestarBriefingParam briefing;
    PokestarBriefingParam result;
    StringBuf *introText;
    // How the downloaded movies of the slots are shown
    u8 slotInfo[8];
} PokestarMovieParam;

// The data of the event that runs a movie
typedef struct {
    BattleSetup *setup;
    PokestarMovieParam *param;
} PokestarMovieEvent;

typedef struct {
    GameSystem *gsys;
    Field *field;
    PokestarBookParam param;
} PokestarPickerEvent;

// The same for overlay 323
typedef struct {
    GameSystem *gsys;
    Field *field;
    PokestarSelectScreenParam param;
} PokestarMenuEvent;

// The same for the record monitor, overlay 325
typedef struct {
    GameSystem *gsys;
    Field *field;
    PokestarRecordMonitorParam param;
} PokestarScreenEvent;

// The data of the event that picks the cast
typedef struct {
    GameSystem *gsys;
    Field *field;
    PokestarSystem *sys;
    PokemonStatusParam status;
    PokemonListParam pokemonList;
} PokestarCastEvent;

// The audience count by grade, chosen as base plus a random value below range
static const struct {
    u32 base;
    u32 range;
} sGradeAudienceRanges[] = {
    { 5, 5 }, { 7, 6 }, { 10, 9 }, { 16, 6 }, { 22, 1 },
};

// What each movie the downloaded movie's field 0 says is shown as, plus one. The original has room for four more
static const u8 sSlotInfo[POKESTAR_MOVIE_COUNT + 4] = {
    0, 11, 11, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4,  4,  4,  5,  5,
    5, 6,  6,  6, 7, 7, 7, 7, 8, 8, 8, 9, 9, 9, 9, 10, 10, 10, 10, 12,
};

// How each movie unlocks: by a kind that EventPokestar_UnlockMovies checks, and the kind's parameter
static const struct {
    u8 kind;
    u8 param;
} sMovieUnlocks[POKESTAR_MOVIE_COUNT] = {
    { POKESTAR_UNLOCK_NONE, 0 },
    { POKESTAR_UNLOCK_HIT_AND_EVENT_FLAG, 0 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 1 },
    { POKESTAR_UNLOCK_HIGH_SCORE, 0 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 3 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 4 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 5 },
    { POKESTAR_UNLOCK_FIRST_MOVIE_WATCHED, 0 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 7 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 8 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 9 },
    { POKESTAR_UNLOCK_EVENT_FLAG, 0 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 11 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 12 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 13 },
    { POKESTAR_UNLOCK_FIRST_MOVIE_WATCHED, 0 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 15 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 16 },
    { POKESTAR_UNLOCK_EVENT_FLAG, 0 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 18 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 19 },
    { POKESTAR_UNLOCK_FIRST_MOVIE_WATCHED, 0 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 21 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 22 },
    { POKESTAR_UNLOCK_MIN_GRADE, 2 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 24 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 25 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 26 },
    { POKESTAR_UNLOCK_FIRST_MOVIE_WATCHED, 27 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 28 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 29 },
    { POKESTAR_UNLOCK_MIN_GRADE, 3 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 31 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 32 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 33 },
    { POKESTAR_UNLOCK_EVENT_FLAG, 0 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 35 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 36 },
    { POKESTAR_UNLOCK_PREVIOUS_HIT, 37 },
    { POKESTAR_UNLOCK_ALL_PREVIOUS_HITS, 0 },
};

static u32 EventPokestar_GetTitleMessageBase(u32 kind, u32 gender);
static void EventPokestar_SetupMovieTrainer(u32 movie, u32 kind, BattleSetupTrainer *trainer, PlayerInfo *playerInfo,
                                            HeapID heapId);
static void EventPokestar_SetupRecordTrainer(u32 movie, BattleSetupTrainer *trainer, PlayerInfo *playerInfo,
                                             HeapID heapId);
static BattleSetup *EventPokestar_CreateFilmSetup(GameSystem *gsys, Field *field, HeapID heapId, u8 movie);
static void EventPokestar_FinishWatchSetup(GameData *gameData, BattleSetup *setup, u32 movie, HeapID heapId);
static BattleSetup *EventPokestar_LoadDownloadedSetup(GameSystem *gsys, Field *field, HeapID heapId, u32 slot);
static BattleSetup *EventPokestar_LoadBlockSetup(GameSystem *gsys, Field *field, HeapID heapId);
static BattleSetup *EventPokestar_LoadWatchSetup(GameSystem *gsys, Field *field, HeapID heapId, u8 slot);
static void EventPokestar_LoadIntroText(PokestarMovieParam *param, BattleSetup *setup, u32 movie, u32 kind,
                                        HeapID heapId);
static BattleSetup *EventPokestar_CreateSetup(PokestarMovieParam *param, GameSystem *gsys, GameData *gameData,
                                              Field *field, HeapID heapId);
static void EventPokestar_FreeSetup(BattleSetup *setup);
static void EventPokestar_StoreRecordedSetup(GameData *gameData, BattleSetup *setup, HeapID heapId);
static void EventPokestar_InitTitleParam(PokestarTitleParam *title, BattleSetup *setup);
static void EventPokestar_FreeTitleParam(PokestarTitleParam *title);
static void EventPokestar_InitBriefingParam(PokestarBriefingParam *briefing, BattleSetup *setup, PlayerInfo *playerInfo,
                                            GameData *gameData);
static void EventPokestar_InitResultParam(PokestarBriefingParam *result, BattleSetup *setup, PlayerInfo *playerInfo,
                                          GameData *gameData);
static void EventPokestar_OnBriefingDone(PokestarBriefingParam *briefing);
static void EventPokestar_ResumeFieldMusic(GameSystem *gsys, GameData *gameData, GameEvent *event, Field *field,
                                           FieldSound *fieldSound);
static GameEventReturnCode EventPokestar_RunWatch(GameEvent *event, u32 *state, void *data);
static void EventPokestar_LoadSlotInfo(GameData *gameData, HeapID heapId, PokestarMovieParam *param);
static GameEventReturnCode EventPokestar_RunFilm(GameEvent *event, u32 *state, void *data);
static GameEvent *EventPokestar_CreateRunEvent(GameSystem *gsys, PokestarMovieParam *param);
static GameEventReturnCode EventPokestar_RunMovie(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventPokestar_RunPicker(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventPokestar_RunMenu(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventPokestar_RunCastSelect(GameEvent *event, u32 *state, void *data);
static void EventPokestar_OnMovieUnlocked(PokestarSave *save, u32 movie);
static GameEventReturnCode EventPokestar_RunScreen(GameEvent *event, u32 *state, void *data);
static void EventPokestar_SetupRecordedOpponent(BattleSetup *setup, HeapID heapId);
static void EventPokestar_ShowCastNames(BattleSetup *setup, HeapID heapId);

// Builds the cast of one side of a movie as a party
void EventPokestar_CreateCastParty(PlayerInfo *playerInfo, PokemonParty *dest, HeapID heapId, u32 movie, u32 side) {
    u32 gender;
    s32 i;
    s32 j;
    u32 trainerId;
    PartyPkm *pkm;
    PokemonParty *party;
    PokestarCastFile *file;
    s32 first;
    s16 count;

    trainerId = getIDAsUInt(playerInfo);
    gender = getTrainerGender(playerInfo);
    party = PokemonParty_Create(heapId);
    pkm = GFL_HeapAllocate(heapId, PokemonParty_GetPkmRawSize(), TRUE, "event_pokewood.c", 156);
    file = GFL_ArcSystemReadHeapNew(ARCID_POKEWOOD_CAST, movie, heapId);
    count = file->count[side];
    PokemonParty_InitCore(party, count);
    first = 0;
    if (side == POKESTAR_CAST_SIDE_OPPONENT) {
        first = file->count[POKESTAR_CAST_SIDE_PLAYER];
    }
    for (i = 0; i < count; i++) {
        PokestarCastMember *member = &file->members[first + i];

        PokemonParty_ClearPkm(pkm);
        PokemonParty_CreatePkm(
            pkm, member->species, member->level, trainerId, PKM_IVS_RANDOM,
            makeSpecialPID(trainerId, member->species, member->form, member->sex, member->ability, FALSE));
        PokemonParty_SetupMetData(pkm, 0, playerInfo, 4, heapId);
        for (j = 0; j < 4; j++) {
            PokemonParty_SetMove(pkm, member->moves[j], j);
        }
        PokemonParty_SetParam(pkm, PKM_PARAM_NATURE, member->nature);
        PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, member->heldItem);
        PokemonParty_SetParam(pkm, PKM_PARAM_IV_HP, member->stats[0].iv);
        PokemonParty_SetParam(pkm, PKM_PARAM_EV_HP, member->stats[0].ev);
        PokemonParty_SetParam(pkm, PKM_PARAM_IV_ATTACK, member->stats[1].iv);
        PokemonParty_SetParam(pkm, PKM_PARAM_EV_ATTACK, member->stats[1].ev);
        PokemonParty_SetParam(pkm, PKM_PARAM_IV_DEFENSE, member->stats[2].iv);
        PokemonParty_SetParam(pkm, PKM_PARAM_EV_DEFENSE, member->stats[2].ev);
        PokemonParty_SetParam(pkm, PKM_PARAM_IV_SPEED, member->stats[3].iv);
        PokemonParty_SetParam(pkm, PKM_PARAM_EV_SPEED, member->stats[3].ev);
        PokemonParty_SetParam(pkm, PKM_PARAM_IV_SP_ATTACK, member->stats[4].iv);
        PokemonParty_SetParam(pkm, PKM_PARAM_EV_SP_ATTACK, member->stats[4].ev);
        PokemonParty_SetParam(pkm, PKM_PARAM_IV_SP_DEFENSE, member->stats[5].iv);
        PokemonParty_SetParam(pkm, PKM_PARAM_EV_SP_DEFENSE, member->stats[5].ev);
        PokemonParty_RecalcStats(pkm);
        PokemonParty_AddPkm(party, pkm);
    }
    GFL_HeapFree(file);
    PokemonParty_Copy(party, dest);
    GFL_HeapFree(pkm);
    GFL_HeapFree(party);
}

void EventPokestar_CreateCastPartyFromSave(PlayerInfo *playerInfo, PokemonParty *dest, HeapID heapId, u32 movie,
                                           u32 side) {
    EventPokestar_CreateCastParty(playerInfo, dest, heapId, movie, side);
}

// The first message of the movie's lines in the bank of its trainers' names, by the kind of the trainer and the sex
static u32 EventPokestar_GetTitleMessageBase(u32 kind, u32 gender) {
    if (kind == POKESTAR_KIND_FILM && gender == GENDER_MALE) {
        return PokewoodCastNames_Text_Brycen;
    }
    if (kind == POKESTAR_KIND_FILM && gender == GENDER_FEMALE) {
        return PokewoodCastNames_Text_Brycen_8;
    }
    if (kind == POKESTAR_KIND_WATCH && gender == GENDER_MALE) {
        return PokewoodCastNames_Text_BrycenMan;
    }
    if (kind == POKESTAR_KIND_WATCH && gender == GENDER_FEMALE) {
        return PokewoodCastNames_Text_BrycenMan_5;
    }
    return PokewoodCastNames_Text_Brycen;
}

// Gives a trainer of the battle the class and name that the movie has for its kind
static void EventPokestar_SetupMovieTrainer(u32 movie, u32 kind, BattleSetupTrainer *trainer, PlayerInfo *playerInfo,
                                            HeapID heapId) {
    PokestarMovieFile *file = GFL_ArcSystemReadHeapNew(ARCID_POKEWOOD_MOVIE, movie, HEAPID_TAIL(heapId));
    unsigned int gender = getTrainerGender(playerInfo);
    MessageData *messageData;
    u32 messageBase;

    trainer->trainerId = 0;
    trainer->aiFlags = 0;
    if (kind == POKESTAR_KIND_FILM) {
        trainer->trainerClass = file->trainerClass[gender * 2];
    } else if (kind == POKESTAR_KIND_WATCH) {
        trainer->trainerClass = file->trainerClass[gender * 2 + 1];
    }
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEWOOD_CAST_NAMES, heapId);
    messageBase = EventPokestar_GetTitleMessageBase(kind, gender);
    GFL_MessageDataLoadStringBuffer(messageData, messageBase + movie, trainer->name);
    GFL_MessageDataFree(messageData);
    EasyChatData_Clear(&trainer->windowWords);
    EasyChatData_Clear(&trainer->loseWords);
    GFL_HeapFree(file);
}

static void EventPokestar_SetupRecordTrainer(u32 movie, BattleSetupTrainer *trainer, PlayerInfo *playerInfo,
                                             HeapID heapId) {
    PokestarMovieFile *file = GFL_ArcSystemReadHeapNew(ARCID_POKEWOOD_MOVIE, movie, HEAPID_TAIL(heapId));
    u32 gender = getTrainerGender(playerInfo);

    trainer->trainerId = 1;
    trainer->aiFlags = 0;
    if (gender == GENDER_MALE) {
        trainer->trainerClass = file->recordedTrainerClass;
    } else if (gender == GENDER_FEMALE) {
        trainer->trainerClass = file->recordedTrainerClass + 1;
    }
    GFL_HeapFree(file);
}

// Sets up the battle of a movie that the player films
static BattleSetup *EventPokestar_CreateFilmSetup(GameSystem *gsys, Field *field, HeapID heapId, u8 movie) {
    GameData *gameData = GSYS_GetGameData(gsys);
    BattleSetup *setup = BattleSetup_Create(heapId);
    PokestarSave *save = PokestarSave_Get(gameData);
    void *buffer = GFL_HeapAllocate(heapId, PokemonParty_GetPkmRawSize(), TRUE, "event_pokewood.c", 329);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    PokestarSystem **sys = GameData_GetPokestarSystemPtr(gameData);
    BattleFieldStatus status;
    u32 grade;

    ResetBattleFieldStatus(&status);
    status.bgId = BATTLE_BG_INDOOR;
    status.terrain = 14;
    BattleSetup_SetTrainer1v1Single(setup, gameData, &status, 0, heapId);
    BattleSetup_AllocRecordBuffer(setup, heapId);
    EventPokestar_SetupMovieTrainer(movie, POKESTAR_KIND_FILM, setup->trainers[1], playerInfo, heapId);
    EventPokestar_CreateCastParty(playerInfo, setup->party[1], heapId, movie, POKESTAR_CAST_SIDE_OPPONENT);
    setup->playerInfo[0] = GetGameDataPlayerInfo(gameData);
    if (PokestarSystem_GetUsePlayerCast(*sys) == 1) {
        PokestarSystem_CopyCast(*sys, gameData, setup->party[0]);
        setup->studioCast = BATTLE_STUDIO_CAST_PLAYER;
    } else {
        EventPokestar_CreateCastParty(playerInfo, setup->party[0], heapId, movie, POKESTAR_CAST_SIDE_PLAYER);
        setup->studioCast = BATTLE_STUDIO_CAST_RENTAL;
    }
    GFL_HeapFree(buffer);
    setup->studioMode = BTL_STUDIO_MODE_FILM;
    setup->studioMovie = movie;
    grade = PokestarSave_GetLevelOfPoints(PokestarSave_GetLevelPoints(save));
    setup->audienceCount = sGradeAudienceRanges[grade].base + GFL_RandomLC(sGradeAudienceRanges[grade].range);
    setup->studioGrade = grade;
    return setup;
}

// Finishes the setup of a movie that is watched: the cast and its trainers
static void EventPokestar_FinishWatchSetup(GameData *gameData, BattleSetup *setup, u32 movie, HeapID heapId) {
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);

    EventPokestar_CreateCastParty(playerInfo, setup->party[1], heapId, movie, POKESTAR_CAST_SIDE_OPPONENT);
    EventPokestar_ShowCastNames(setup, heapId);
    EventPokestar_SetupRecordedOpponent(setup, heapId);
}

static BattleSetup *EventPokestar_LoadDownloadedSetup(GameSystem *gsys, Field *field, HeapID heapId, u32 slot) {
    GameData *gameData = GSYS_GetGameData(gsys);
    BattleSetup *setup;
    u32 movie;

    if (Pokestar_LoadDownloadedMovie(GameData_GetSaveControl(gameData), heapId, slot) == 1) {
        setup = BattleSetup_Create(heapId);
        BattleSetup_Reset(setup);
        BattleSetup_InitForRecord(setup, gameData, heapId);
        BattleRecord_LoadToolOverlay();
        movie = Pokestar_GetLoadedMovieField(POKESTAR_BLOCK_FIELD_MOVIE, 0);
        BattleRecordTool_LoadSetup(setup, BATTLE_RECORD_TOOL_SOURCE_POKESTAR, heapId);
        BattleRecord_UnloadToolOverlay();
        EventPokestar_FinishWatchSetup(gameData, setup, movie, heapId);
        return setup;
    }
    return NULL;
}

static BattleSetup *EventPokestar_LoadBlockSetup(GameSystem *gsys, Field *field, HeapID heapId) {
    GameData *gameData = GSYS_GetGameData(gsys);
    BattleSetup *setup;

    loadPokestarAndCheck(GameData_GetSaveControl(gameData), heapId, 0);
    setup = BattleSetup_Create(heapId);
    BattleSetup_Reset(setup);
    BattleSetup_InitForRecord(setup, gameData, heapId);
    BattleRecord_LoadToolOverlay();
    BattleRecordTool_LoadSetup(setup, BATTLE_RECORD_TOOL_SOURCE_POKESTAR, heapId);
    BattleRecord_UnloadToolOverlay();
    EventPokestar_FinishWatchSetup(gameData, setup, setup->studioMovie, heapId);
    return setup;
}

static BattleSetup *EventPokestar_LoadWatchSetup(GameSystem *gsys, Field *field, HeapID heapId, u8 slot) {
    BattleSetup *setup;

    if (slot == POKESTAR_BLOCK_SLOT) {
        return EventPokestar_LoadBlockSetup(gsys, field, heapId);
    }
    setup = EventPokestar_LoadDownloadedSetup(gsys, field, heapId, slot);
    GameBeacon_BroadcastPokestarWatching(setup->studioMovie);
    return setup;
}

// Loads the lines the movie opens with
static void EventPokestar_LoadIntroText(PokestarMovieParam *param, BattleSetup *setup, u32 movie, u32 kind,
                                        HeapID heapId) {
    u32 gender = getTrainerGender(setup->playerInfo[0]);
    u32 isMale = TRUE;
    MessageData *messageData;

    if (gender != GENDER_MALE) {
        isMale = FALSE;
    }
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE,
                                            TEXT_BANK_POKEWOOD_BOOK_MOVIE_00_GIRL + movie * 2 + (u8)isMale, heapId);
    if (kind == POKESTAR_KIND_FILM) {
        param->introText = GFL_MessageDataLoadStringBufferNew(messageData, 0);
    } else if (kind == POKESTAR_KIND_WATCH) {
        param->introText = GFL_MessageDataLoadStringBufferNew(messageData, 1);
    }
    setup->trainerNames[1] = param->introText;
    GFL_MessageDataFree(messageData);
}

// Sets up the battle of the movie that the event runs
static BattleSetup *EventPokestar_CreateSetup(PokestarMovieParam *param, GameSystem *gsys, GameData *gameData,
                                              Field *field, HeapID heapId) {
    PokestarSave *save = PokestarSave_Get(gameData);
    BattleSetup *setup;
    PokestarMovieFile *file;

    switch (param->kind) {
    case 0:
    case POKESTAR_KIND_FILM:
        setup = EventPokestar_CreateFilmSetup(gsys, field, heapId, param->movie);
        setup->fieldSituation.bgm = SEQ_BGM_PW_FILMING;
        setup->fieldSituation.windowBgm = SEQ_BGM_WIN1;
        EventPokestar_LoadIntroText(param, setup, param->movie, POKESTAR_KIND_FILM, heapId);
        break;
    case POKESTAR_KIND_WATCH:
        setup = EventPokestar_LoadWatchSetup(gsys, field, heapId, param->slot);
        file = GFL_ArcSystemReadHeapNew(ARCID_POKEWOOD_MOVIE, setup->studioMovie, HEAPID_TAIL(heapId));
        setup->fieldSituation.bgm = file->bgm;
        setup->fieldSituation.windowBgm = file->hitEndingBgm;
        setup->studioFlopEndingBgm = file->flopEndingBgm;
        setup->studioStrangeEndingBgm = file->strangeEndingBgm;
        EventPokestar_LoadIntroText(param, setup, setup->studioMovie, POKESTAR_KIND_WATCH, heapId);
        GFL_HeapFree(file);
        Config_SetBattleScene(setup->config, 0);
        setup->studioSkipDisabled = 1;
        if (setup->studioMovie < POKESTAR_MOVIE_COUNT && PokestarSave_IsSlotWatched(save, param->slot) != 0) {
            setup->studioSkipDisabled = 0;
        }
        break;
    }
    setup->badgeCount = 8;
    return setup;
}

static void EventPokestar_FreeSetup(BattleSetup *setup) {
    if (setup->studioMode == BTL_STUDIO_MODE_PLAYBACK) {
        GFL_HeapFree(setup->playerInfo[0]);
        BattleSetup_FreeForRecord(setup);
    }
    BattleSetup_Free(setup);
}

// Keeps the battle of the film as a recording that can be watched
static void EventPokestar_StoreRecordedSetup(GameData *gameData, BattleSetup *setup, HeapID heapId) {
    GameData_GetPokestarSystemPtr(gameData);
    BattleRecord_LoadToolOverlay();
    setup->trainers[0] = TrainerBattleSetup_Create(heapId);
    EventPokestar_SetupRecordTrainer(setup->studioMovie, setup->trainers[0], setup->playerInfo[0], heapId);
    BattleRecordTool_StoreSetup(setup);
    BattleRecord_UnloadToolOverlay();
}

static void EventPokestar_InitTitleParam(PokestarTitleParam *title, BattleSetup *setup) {
    StringBuf *name = GFL_StringBufCreate(16, HEAPID_GAME_EVENT);
    PartyPkm *pkm = GFL_HeapAllocate(HEAPID_GAME_EVENT, PokemonParty_GetPkmRawSize(), FALSE, "event_pokewood.c", 694);
    u32 species;
    MessageData *messageData;

    BattleRecord_LoadToolOverlay();
    Pokestar_GetLoadedMovieField(POKESTAR_BLOCK_FIELD_PKM_0, pkm);
    species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_SPECIES_NAMES, HEAPID_TAIL(HEAPID_GAME_EVENT));
    GFL_MessageDataLoadStringBuffer(messageData, species, name);
    GFL_MessageDataFree(messageData);
    title->title = name;
    BattleRecord_UnloadToolOverlay();
    GFL_HeapFree(pkm);
    title->movie = setup->studioMovie;
    title->gender = getTrainerGender(setup->playerInfo[0]);
}

static void EventPokestar_FreeTitleParam(PokestarTitleParam *title) {
    GFL_StringBufFree(title->title);
}

static void EventPokestar_InitBriefingParam(PokestarBriefingParam *briefing, BattleSetup *setup, PlayerInfo *playerInfo,
                                            GameData *gameData) {
    briefing->movie = setup->studioMovie;
    briefing->audienceCount = setup->audienceCount;
    briefing->setup = setup;
    briefing->playerInfo = playerInfo;
    briefing->noSkip = setup->studioSkipDisabled;
}

static void EventPokestar_InitResultParam(PokestarBriefingParam *result, BattleSetup *setup, PlayerInfo *playerInfo,
                                          GameData *gameData) {
    result->saveControl = GameData_GetSaveControl(gameData);
    result->gameData = gameData;
    result->playerInfo = playerInfo;
    result->audienceCount = setup->audienceCount;
    result->audience = setup->audience;
    result->setup = setup;
    result->movie = setup->studioMovie;
    result->noSkip = setup->studioSkipDisabled;
}

static void EventPokestar_OnBriefingDone(PokestarBriefingParam *briefing) {
}

static void EventPokestar_ResumeFieldMusic(GameSystem *gsys, GameData *gameData, GameEvent *event, Field *field,
                                           FieldSound *fieldSound) {
    u8 season = GameData_GetSeason(gameData);
    u32 bgm = GetMapBGMIDByPlayerState2(gameData, Field_GetPlayerStateZoneID(field), season);

    GameEvent_ChainNext(event, EventBGMChange_Create(gsys, bgm, 30, 60));
    FieldSound_ResumeAmbience(fieldSound, 2);
}

enum {
    STEP_FADE_OUT_BGM,
    STEP_CLOSE_FIELD,
    STEP_START_TITLE,
    STEP_FREE_TITLE,
    STEP_START_BRIEFING,
    STEP_END_BRIEFING,
    STEP_START_BATTLE,
    STEP_START_RESULT,
    STEP_OPEN_FIELD,
    STEP_RESUME_MUSIC,
    STEP_RECORD_RESULT,
    STEP_WATCH_DONE,
};

// Runs a movie that is watched: the title card, the briefing, the battle, and the screen after it
static GameEventReturnCode EventPokestar_RunWatch(GameEvent *event, u32 *state, void *data) {
    PokestarMovieEvent *work = data;
    PokestarMovieParam *param = work->param;
    GameSystem *gsys = param->gsys;
    Field *field = GSYS_GetField(gsys);
    GameData *gameData = GSYS_GetGameData(gsys);
    FieldSound *fieldSound = GameData_GetFieldSoundSystem(gameData);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    PokestarSave *save = PokestarSave_Get(gameData);

    switch (*state) {
    case STEP_FADE_OUT_BGM:
        work->setup = EventPokestar_CreateSetup(param, gsys, gameData, field, param->heapId);
        GameEvent_ChainNext(event, CreateBGMFadeOutEvent(gsys, 20));
        (*state)++;
        break;
    case STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, field));
        (*state)++;
        break;
    case STEP_START_TITLE:
        EventPokestar_InitTitleParam(&param->title, work->setup);
        GSYS_QueueProcAsEvent(event, OVERLAY_POKESTAR_COUNT, &POKESTAR_COUNT_PROC_FUNCTIONS, &param->title);
        (*state)++;
        break;
    case STEP_FREE_TITLE:
        EventPokestar_FreeTitleParam(&param->title);
        (*state)++;
        break;
    case STEP_START_BRIEFING:
        EventPokestar_InitBriefingParam(&param->briefing, work->setup, playerInfo, gameData);
        GSYS_QueueProcAsEvent(event, OVERLAY_POKESTAR_BRIEFING, &POKESTAR_BRIEFING_PROC_FUNCTIONS, &param->briefing);
        (*state)++;
        break;
    case STEP_END_BRIEFING:
        work->setup->audience = param->briefing.audience;
        if (param->briefing.skip != 0) {
            *state = STEP_OPEN_FIELD;
        } else {
            (*state)++;
        }
        EventPokestar_OnBriefingDone(&param->briefing);
        break;
    case STEP_START_BATTLE:
        GFL_SoundBGMPlay(work->setup->fieldSituation.bgm, 0xffff);
        GSYS_QueueProcAsEvent(event, OVERLAY_BATTLE_MAIN, &BATTLE_PROC_FUNCTIONS, work->setup);
        (*state)++;
        break;
    case STEP_START_RESULT:
        if (work->setup->recordPlayQuit == 0) {
            EventPokestar_InitResultParam(&param->result, work->setup, playerInfo, gameData);
            GSYS_QueueProcAsEvent(event, OVERLAY_POKESTAR_BRIEFING, &POKESTAR_BRIEFING_CREDITS_PROC_FUNCTIONS,
                                  &param->result);
        }
        (*state)++;
        break;
    case STEP_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case STEP_RESUME_MUSIC:
        EventPokestar_ResumeFieldMusic(gsys, gameData, event, field, fieldSound);
        (*state)++;
        break;
    case STEP_RECORD_RESULT: {
        PokestarSystem *sys;
        u16 *var;

        GFL_StringBufFree(param->introText);
        if (work->setup->studioMovie < POKESTAR_MOVIE_COUNT) {
            sys = *GameData_GetPokestarSystemPtr(gameData);
            var = PokestarSystem_GetResultVar(sys);
            if (var != NULL) {
                *var = (work->setup->result != BATTLE_RESULT_FLEE) ? TRUE : FALSE;
                if (*var != 0) {
                    PokestarSystem_SetResultFlag(sys, gameData, work->setup->studioMovie, work->setup->studioEnding);
                    PokestarSystem_AddGradePoints(gameData, sys, work->setup->studioEnding, param->slot);
                    PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_WATCHED, work->setup->studioMovie);
                    Pokestar_CheckMedals(gameData);
                    EventPokestar_UnlockMovies(save, gameData, work->setup->studioMovie, work->setup->studioEnding,
                                               work->setup->studioScore);
                }
            }
        }
        EventPokestar_FreeSetup(work->setup);
        (*state)++;
        break;
    }
    case STEP_WATCH_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

// Looks up which of the downloaded movies of the slots load, and what each is shown as
static void EventPokestar_LoadSlotInfo(GameData *gameData, HeapID heapId, PokestarMovieParam *param) {
    PokestarSave *save = PokestarSave_Get(gameData);
    SaveControl *saveControl = GameData_GetSaveControl(gameData);
    int slot;

    BattleRecord_LoadToolOverlay();
    for (slot = 0; slot < 8; slot++) {
        if (Pokestar_LoadDownloadedMovie(saveControl, heapId, slot) == 1) {
            param->slotInfo[slot] = sSlotInfo[Pokestar_GetLoadedMovieField(POKESTAR_BLOCK_FIELD_MOVIE, 0)] + 1;
        } else {
            param->slotInfo[slot] = 0;
        }
    }
    BattleRecord_UnloadToolOverlay();
}

// Runs a movie that the player films: the battle, and what it records
enum {
    STEP_FILM_START_BGM,
    STEP_FILM_START_ENCOUNTER,
    STEP_FILM_CLOSE_FIELD,
    STEP_FILM_START_BATTLE,
    STEP_FILM_STORE_RESULT,
    STEP_FILM_BGM_FADE_POP,
    STEP_FILM_OPEN_FIELD,
    STEP_FILM_BGM_FADE_WAIT,
    STEP_FILM_MAP_ENTRANCE_IN,
    STEP_FILM_RECORD_RESULT,
    STEP_FILM_DONE,
};

static GameEventReturnCode EventPokestar_RunFilm(GameEvent *event, u32 *state, void *data) {
    PokestarMovieEvent *work = data;
    PokestarMovieParam *param = work->param;
    GameSystem *gsys = param->gsys;
    Field *field = GSYS_GetField(gsys);
    GameData *gameData = GSYS_GetGameData(gsys);
    FieldSound *fieldSound = GameData_GetFieldSoundSystem(gameData);

    switch (*state) {
    case STEP_FILM_START_BGM:
        work->setup = EventPokestar_CreateSetup(param, gsys, gameData, field, param->heapId);
        GameEvent_ChainNext(event, EventBattleBGMPlay_Create(gsys, work->setup->fieldSituation.bgm));
        (*state)++;
        break;
    case STEP_FILM_START_ENCOUNTER:
        EncounterEffect_StartEvent(Field_GetEncounterEffect(field), event, 29);
        (*state)++;
        break;
    case STEP_FILM_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, field));
        (*state)++;
        break;
    case STEP_FILM_START_BATTLE:
        FieldSound_SetPlayerVolumeFade(fieldSound, 127, 1);
        GSYS_QueueProcAsEvent(event, OVERLAY_BATTLE_MAIN, &BATTLE_PROC_FUNCTIONS, work->setup);
        (*state)++;
        break;
    case STEP_FILM_STORE_RESULT:
        if (work->setup->result != BATTLE_RESULT_FLEE) {
            EventPokestar_LoadSlotInfo(gameData, param->heapId, param);
            EventPokestar_StoreRecordedSetup(gameData, work->setup, param->heapId);
        }
        (*state)++;
        break;
    case STEP_FILM_BGM_FADE_POP:
        GameEvent_ChainNext(event, EventBGMFadePop_Create(gsys));
        (*state)++;
        break;
    case STEP_FILM_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case STEP_FILM_BGM_FADE_WAIT:
        GameEvent_ChainNext(event, EventBGMFadeWait_Create(gsys));
        (*state)++;
        break;
    case STEP_FILM_MAP_ENTRANCE_IN:
        GameEvent_ChainNext(event,
                            CallFieldMapEntranceInTransition(gsys, field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        (*state)++;
        break;
    case STEP_FILM_RECORD_RESULT: {
        PokestarSystem *sys;
        u16 *var;

        GFL_StringBufFree(param->introText);
        sys = *GameData_GetPokestarSystemPtr(gameData);
        GameData_GetRecords(gameData);
        var = PokestarSystem_GetResultVar(sys);
        if (var != NULL) {
            *var = (work->setup->result != BATTLE_RESULT_FLEE) ? TRUE : FALSE;
        }
        PokestarSystem_SetRecord(sys, work->setup, work->setup->studioMovie);
        PokestarSystem_SetSlotInfo(sys, param->slotInfo);
        EventPokestar_FreeSetup(work->setup);
        (*state)++;
        break;
    }
    case STEP_FILM_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEvent *EventPokestar_CreateRunEvent(GameSystem *gsys, PokestarMovieParam *param) {
    GameEvent *event;
    PokestarMovieEvent *work;

    if (param->kind == POKESTAR_KIND_FILM) {
        event = GameEvent_Create(gsys, NULL, EventPokestar_RunFilm, sizeof(PokestarMovieEvent));
    } else {
        event = GameEvent_Create(gsys, NULL, EventPokestar_RunWatch, sizeof(PokestarMovieEvent));
    }
    work = GameEvent_GetData(event);
    work->param = param;
    return event;
}

enum {
    STEP_START_RUN,
    STEP_SAVE_BLOCK,
};

// Runs a movie, keeping its data in the Pokewood block meanwhile
static GameEventReturnCode EventPokestar_RunMovie(GameEvent *event, u32 *state, void *data) {
    PokestarMovieParam *param = data;
    GameSystem *gsys = param->gsys;
    PokestarSystem *sys = *GameData_GetPokestarSystemPtr(GSYS_GetGameData(gsys));

    switch (*state) {
    case STEP_START_RUN:
        allocatePokestarBlk(param->heapId);
        GameEvent_ChainNext(event, EventPokestar_CreateRunEvent(gsys, param));
        *state = STEP_SAVE_BLOCK;
        break;
    case STEP_SAVE_BLOCK:
        savePokestarBlk(PokestarSystem_GetPokestarBlk(sys));
        freeAndClearPokestarBlk();
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

// Films a movie: args are the slot and the movie
GameEvent *EventPokestar_CreateFilmEvent(GameSystem *gsys, void *args) {
    u32 *values = args;
    GameEvent *event = GameEvent_Create(gsys, NULL, EventPokestar_RunMovie, sizeof(PokestarMovieParam));
    PokestarMovieParam *param = GameEvent_GetData(event);

    param->gsys = gsys;
    param->slot = values[0];
    param->movie = values[1];
    param->heapId = HEAPID_GAME_EVENT;
    param->kind = POKESTAR_KIND_FILM;
    return event;
}

// Watches the downloaded movie of the slot args points to
GameEvent *EventPokestar_CreateWatchSlotEvent(GameSystem *gsys, void *args) {
    u32 slot = *(u32 *)args;
    GameEvent *event = GameEvent_Create(gsys, NULL, EventPokestar_RunMovie, sizeof(PokestarMovieParam));
    PokestarMovieParam *param = GameEvent_GetData(event);

    param->gsys = gsys;
    param->heapId = HEAPID_GAME_EVENT;
    param->slot = slot;
    param->kind = POKESTAR_KIND_WATCH;
    return event;
}

// Watches the movie that was just filmed
GameEvent *EventPokestar_CreateWatchBlockEvent(GameSystem *gsys, void *args) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventPokestar_RunMovie, sizeof(PokestarMovieParam));
    PokestarMovieParam *param = GameEvent_GetData(event);

    param->gsys = gsys;
    param->heapId = HEAPID_GAME_EVENT;
    param->slot = POKESTAR_BLOCK_SLOT;
    param->kind = POKESTAR_KIND_WATCH;
    return event;
}

// Puts up the screen of overlay 322 that picks a movie
GameEvent *EventPokestar_CreateMoviePickerEvent(GameSystem *gsys, void *args) {
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventPokestar_RunPicker, sizeof(PokestarPickerEvent));
    PokestarPickerEvent *work = GameEvent_GetData(event);

    MI_CpuFill8(work, 0, sizeof(PokestarPickerEvent));
    work->gsys = gsys;
    work->field = field;
    work->param = *(PokestarBookParam *)args;
    return event;
}

enum {
    STEP_OPEN_PICKER,
    STEP_SET_MOVIE,
};

static GameEventReturnCode EventPokestar_RunPicker(GameEvent *event, u32 *state, void *data) {
    PokestarPickerEvent *work = data;

    switch (*state) {
    case STEP_OPEN_PICKER:
        GameEvent_ChainNext(event, EventFieldSubprocessTransition_Create(work->gsys, work->field, OVERLAY_POKESTAR_BOOK,
                                                                         &POKESTAR_BOOK_PROC_FUNCTIONS, &work->param));
        *state = STEP_SET_MOVIE;
        break;
    case STEP_SET_MOVIE:
        if (work->param.result != NULL && *work->param.result == POKESTAR_BOOK_CANCEL) {
            *work->param.result = POKESTAR_PICKER_CANCEL;
        } else {
            PokestarSystem **sys = GameData_GetPokestarSystemPtr(GSYS_GetGameData(work->gsys));

            PokestarSystem_SetMovie(*sys, *work->param.result);
        }
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventPokestar_CreateMenuEvent(GameSystem *gsys, void *args) {
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventPokestar_RunMenu, sizeof(PokestarMenuEvent));
    PokestarMenuEvent *work = GameEvent_GetData(event);

    MI_CpuFill8(work, 0, sizeof(PokestarMenuEvent));
    work->gsys = gsys;
    work->field = field;
    work->param = *(PokestarSelectScreenParam *)args;
    return event;
}

enum {
    STEP_OPEN_MENU,
    STEP_FINISH_MENU,
};

static GameEventReturnCode EventPokestar_RunMenu(GameEvent *event, u32 *state, void *data) {
    PokestarMenuEvent *work = data;

    switch (*state) {
    case STEP_OPEN_MENU:
        GameEvent_ChainNext(
            event, EventFieldSubprocessTransition_Create(work->gsys, work->field, OVERLAY_POKESTAR_SELECTSCREEN,
                                                         &POKESTAR_SELECTSCREEN_PROC_FUNCTIONS, &work->param));
        *state = STEP_FINISH_MENU;
        break;
    case STEP_FINISH_MENU:
        if (work->param.result != NULL && *work->param.result == POKESTAR_SELECTSCREEN_CANCEL) {
            *work->param.result = POKESTAR_SELECTSCREEN_CANCEL;
        } else {
            GSYS_GetGameData(work->gsys);
        }
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    STEP_CAST_FADE_OUT,
    STEP_CAST_CLOSE_FIELD,
    STEP_CAST_SELECT,
    STEP_CAST_OPEN_FIELD,
    STEP_CAST_FADE_IN,
    STEP_SET_CAST,
};

// Picks the cast from the party
static GameEventReturnCode EventPokestar_RunCastSelect(GameEvent *event, u32 *state, void *data) {
    PokestarCastEvent *work = data;
    GameSystem *gsys = work->gsys;

    switch (*state) {
    case STEP_CAST_FADE_OUT:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceOutTransitionDefault(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0));
        (*state)++;
        break;
    case STEP_CAST_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, work->field));
        (*state)++;
        break;
    case STEP_CAST_SELECT:
        GameEvent_ChainNext(event, EventPokemonList_Create(gsys, work->field, &work->pokemonList, &work->status));
        (*state)++;
        break;
    case STEP_CAST_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case STEP_CAST_FADE_IN:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceInTransition(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        (*state)++;
        break;
    case STEP_SET_CAST:
        PokestarSystem_SetCastFromPokemonList(work->sys, &work->pokemonList);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventPokestar_CreateCastSelectEvent(GameSystem *gsys, void *args) {
    PokestarSystem *sys = args;
    GameData *gameData = GSYS_GetGameData(gsys);
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventPokestar_RunCastSelect, sizeof(PokestarCastEvent));
    PokestarCastEvent *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->field = field;
    work->sys = sys;
    PokestarSystem_SetupPokemonList(sys, gameData, &work->pokemonList);
    PokestarSystem_SetupPokemonStatus(sys, gameData, &work->status);
    return event;
}

static void EventPokestar_OnMovieUnlocked(PokestarSave *save, u32 movie) {
}

// Unlocks the movies whose conditions the player now meets
void EventPokestar_UnlockMovies(PokestarSave *save, GameData *gameData, u32 movie, u32 result, s32 score) {
    int i;

    for (i = 0; i < POKESTAR_MOVIE_COUNT; i++) {
        u32 count = 0;
        int j;

        if (PokestarSave_CheckFlag(save, POKESTAR_FLAG_LIST_UNLOCKED, i)) {
            continue;
        }
        switch (sMovieUnlocks[i].kind) {
        case POKESTAR_UNLOCK_PREVIOUS_HIT:
            if (movie == sMovieUnlocks[i].param && result == STUDIO_ENDING_HIT) {
                PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_UNLOCKED, i);
                EventPokestar_OnMovieUnlocked(save, i);
            }
            break;
        case POKESTAR_UNLOCK_MIN_GRADE:
            if (PokestarSave_GetLevelOfPoints(PokestarSave_GetLevelPoints(save)) >= sMovieUnlocks[i].param) {
                PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_UNLOCKED, i);
                EventPokestar_OnMovieUnlocked(save, i);
            }
            break;
        case POKESTAR_UNLOCK_HIGH_SCORE:
            if (score >= 5000) {
                PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_UNLOCKED, i);
                EventPokestar_OnMovieUnlocked(save, i);
            }
            break;
        case POKESTAR_UNLOCK_EVENT_FLAG:
            if (EventWork_FlagGet(GameData_GetEventWork(gameData), EVENT_FLAG_GAME_CLEARED)) {
                PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_UNLOCKED, i);
                EventPokestar_OnMovieUnlocked(save, i);
            }
            break;
        case POKESTAR_UNLOCK_HIT_AND_EVENT_FLAG:
            if (PokestarSave_CheckFlag(save, POKESTAR_FLAG_LIST_HIT_ENDING, sMovieUnlocks[i].param) &&
                EventWork_FlagGet(GameData_GetEventWork(gameData), EVENT_FLAG_GAME_CLEARED)) {
                PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_UNLOCKED, i);
                EventPokestar_OnMovieUnlocked(save, i);
            }
            break;
        case POKESTAR_UNLOCK_ALL_PREVIOUS_HITS:
            for (j = 0; j < POKESTAR_MOVIE_COUNT - 1; j++) {
                count += PokestarSave_CheckFlag(save, POKESTAR_FLAG_LIST_HIT_ENDING, j);
            }
            if (count == POKESTAR_MOVIE_COUNT - 1) {
                PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_UNLOCKED, i);
                EventPokestar_OnMovieUnlocked(save, i);
            }
            break;
        case POKESTAR_UNLOCK_FIRST_MOVIE_WATCHED:
            if (PokestarSave_CheckFlag(save, POKESTAR_FLAG_LIST_WATCHED, 0)) {
                PokestarSave_SetFlag(save, POKESTAR_FLAG_LIST_UNLOCKED, i);
                EventPokestar_OnMovieUnlocked(save, i);
            }
            break;
        }
    }
}

// How the movie unlocks: 1 to 7, as the switch of EventPokestar_UnlockMovies has it
u8 EventPokestar_GetUnlockKind(u32 movie) {
    return sMovieUnlocks[movie].kind;
}

// Puts up the screen of overlay 325
GameEvent *EventPokestar_CreateScreenEvent(GameSystem *gsys, void *args) {
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventPokestar_RunScreen, sizeof(PokestarScreenEvent));
    PokestarScreenEvent *work = GameEvent_GetData(event);

    MI_CpuFill8(work, 0, sizeof(PokestarScreenEvent));
    work->gsys = gsys;
    work->field = field;
    work->param = *(PokestarRecordMonitorParam *)args;
    return event;
}

enum {
    STEP_OPEN_MONITOR,
    STEP_SCREEN_DONE,
};

static GameEventReturnCode EventPokestar_RunScreen(GameEvent *event, u32 *state, void *data) {
    PokestarScreenEvent *work = data;

    switch (*state) {
    case STEP_OPEN_MONITOR:
        GameEvent_ChainNext(
            event, EventFieldSubprocessTransition_Create(work->gsys, work->field, OVERLAY_POKESTAR_RECORD_MONITOR,
                                                         &POKESTAR_RECORD_MONITOR_PROC_FUNCTIONS, &work->param));
        *state = STEP_SCREEN_DONE;
        break;
    case STEP_SCREEN_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

// Gives the opponent of a movie that is watched its class and name
static void EventPokestar_SetupRecordedOpponent(BattleSetup *setup, HeapID heapId) {
    EventPokestar_SetupMovieTrainer(setup->studioMovie, POKESTAR_KIND_WATCH, setup->trainers[1], setup->playerInfo[0],
                                    heapId);
    setup->trainers[1]->trainerId = 1;
}

// Shows the cast that has Pokéstar-only species under their names
static void EventPokestar_ShowCastNames(BattleSetup *setup, HeapID heapId) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKEWOOD_CAST_NAMES, HEAPID_TAIL(heapId));
    PokestarCastFile *file = GFL_ArcSystemReadHeapNew(ARCID_POKEWOOD_CAST, setup->studioMovie, HEAPID_TAIL(heapId));
    PokemonParty *party = setup->party[1];
    int i;

    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL) != 0) {
            PokestarCastMember *member = &file->members[file->count[POKESTAR_CAST_SIDE_PLAYER] + i];

            if (member->species == PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL)) {
                PokemonParty_SetParam(pkm, PKM_PARAM_SPECIES, member->shownSpecies);
                PokemonParty_RecalcStats(pkm);
                if (member->shownSpecies >= POKESTAR_CAST_SPECIES_FIRST &&
                    member->shownSpecies <= POKESTAR_CAST_SPECIES_LAST) {
                    StringBuf *name = GFL_MessageDataLoadStringBufferNew(messageData, member->shownSpecies -
                                                                                          POKESTAR_CAST_MESSAGE_OFFSET);

                    PokemonParty_SetParam(pkm, PKM_PARAM_NICKNAME, (u32)name);
                    GFL_StringBufFree(name);
                }
            }
        }
    }
    GFL_HeapFree(file);
    GFL_MessageDataFree(messageData);
}
