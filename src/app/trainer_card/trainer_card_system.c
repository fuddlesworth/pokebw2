// The ROM names this file trcard_sys.c.
// The trainer card's data, which this file gathers from the save, and the procs that run overlay 186's trainer card
// screen and the screens it calls. The name is the ROM's string, from GFL_HeapAllocate's asserts

#include "types.h"
#include "app/easy_chat/easy_chat_select.h"
#include "app/medal_box/medal_box_medal_info_beacon.h"
#include "app/trainer_card/trainer_card_system.h"
#include "constants/version.h"
#include "field/event/event_one_time_gifts.h"
#include "field/event/event_proc_link.h"
#include "field/map/map.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/rtc.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/game/game_record.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/net/net_game_beacon.h"
#include "system/net/net_game_comm.h"
#include "system/player/player_medal_box.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_adventure.h"
#include "system/save_data/save_data_c_gear.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_pokestar.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_world_tournament.h"
#include "system/system_easy_chat.h"

// The steps of the proc, which runs the screens one after another
enum {
    TRAINER_CARD_SEQUENCE_START,
    TRAINER_CARD_SEQUENCE_CARD,
    TRAINER_CARD_SEQUENCE_CARD_WAIT,
    TRAINER_CARD_SEQUENCE_GREETING,
    TRAINER_CARD_SEQUENCE_GREETING_WAIT,
    TRAINER_CARD_SEQUENCE_OTHER,
    TRAINER_CARD_SEQUENCE_OTHER_WAIT,
    TRAINER_CARD_SEQUENCE_MEDAL,
    TRAINER_CARD_SEQUENCE_MEDAL_WAIT,
    TRAINER_CARD_SEQUENCE_END,
};

// The start of overlay 187's MedalInfoParam (app/medal_info.h), as far as its mode 1 reads it
typedef struct {
    u32 mode;
    u16 heapId;
    StringBuf *name;
    u16 medal;
    u16 medalCount;
    u8 rank;
    u8 year;
    u8 month;
    u8 day;
    // 1 to return to the field
    u32 result;
} TrainerCardMedalParam;

typedef struct {
    u32 heapId;
    u32 unk04;
    GameProcManager *procManager;
    EasyChatSelectParam greeting;
    TrainerCardMedalParam medal;
    TrainerCardParam *param;
    // The card's unionView when the screen opened
    u32 startUnionView;
} TrainerCardSystemWork;

static BOOL TrainerCardSystem_InitView(GameProc *proc, u32 *state, void *param, void *work);
static BOOL TrainerCardSystem_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL TrainerCardSystem_ExitView(GameProc *proc, u32 *state, void *param, void *work);
static BOOL TrainerCardSystem_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL TrainerCardSystem_Exit(GameProc *proc, u32 *state, void *param, void *work);

// The order of the declarations gives the order of the tables, which MWCC sorts by size
const GameProcFunctions TRAINER_CARD_SYSTEM_PROC_FUNCTIONS = {
    TrainerCardSystem_Init,
    TrainerCardSystem_Main,
    TrainerCardSystem_Exit,
};

const GameProcFunctions TRAINER_CARD_SYSTEM_VIEW_PROC_FUNCTIONS = {
    TrainerCardSystem_InitView,
    TrainerCardSystem_Main,
    TrainerCardSystem_ExitView,
};

static const GameProcFunctions TRAINER_CARD_SCREEN_PROC_FUNCTIONS = {
    TrainerCard_Init,
    TrainerCard_Main,
    TrainerCard_Exit,
};

// The records that each sum on the card adds up, ending at 0
static const u16 TRAINER_CARD_RECORD_SUMS[9][7] = {
    { 0xc, 0xd, 0x10, 0x11, 0x24, 0x25, 0x5a },
    { 0xd, 0x11, 0x25 },
    { 0xe, 0x12, 0x26 },
    { 0xf, 0x13, 0x27 },
    { 0xc, 0x10, 0x24, 0x5a },
    { 0x5 },
    { 0x6 },
    { 0x71 },
    { 0x72, 0x74 },
};

static u32 TrainerCardSystem_SequenceStart(TrainerCardSystemWork *work, TrainerCardParam *param);
static u32 TrainerCardSystem_SequenceCard(TrainerCardSystemWork *work);
static u32 TrainerCardSystem_SequenceCardWait(TrainerCardSystemWork *work);
static u32 TrainerCardSystem_SequenceGreeting(TrainerCardSystemWork *work);
static u32 TrainerCardSystem_SequenceGreetingWait(TrainerCardSystemWork *work);
static u32 TrainerCardSystem_SequenceOther(TrainerCardSystemWork *work);
static u32 TrainerCardSystem_SequenceOtherWait(TrainerCardSystemWork *work);
static u32 TrainerCardSystem_SequenceMedal(TrainerCardSystemWork *work);
static u32 TrainerCardSystem_SequenceMedalWait(TrainerCardSystemWork *work);
static u32 TrainerCardData_SumRecords(GameRecords *records, u32 row, u32 max);

// Runs the screen's proc manager, and frees it when the screen has ended
static BOOL TrainerCardSystem_UpdateProcManager(GameProcManager **procManager) {
    if (*procManager != NULL && GFL_ProcManagerUpdate(*procManager) == FALSE) {
        FreeGameProcManager(*procManager);
        *procManager = NULL;
        return TRUE;
    }
    return FALSE;
}

static BOOL TrainerCardSystem_Init(GameProc *proc, u32 *state, void *param, void *data) {
    TrainerCardParam *cardParam = param;
    TrainerCardSystemWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_TRAINER_CARD, 0x29000);
    work = GFL_ProcInitSubsystem(proc, sizeof(TrainerCardSystemWork), HEAPID_TRAINER_CARD);
    MI_CpuFill8(work, 0, sizeof(TrainerCardSystemWork));
    work->heapId = HEAPID_TRAINER_CARD;
    work->param = GFL_HeapAllocate(work->heapId, sizeof(TrainerCardParam), TRUE, "trcard_sys.c", 178);
    *work->param = *cardParam;
    work->param->data = GFL_HeapAllocate(work->heapId, sizeof(TrainerCardData), TRUE, "trcard_sys.c", 180);
    work->param->shownData = work->param->data;
    TrainerCardData_Fill(work->param->shownData, cardParam->gameData, FALSE, work->param->canEdit, work->heapId);
    TrainerCardData_FillExtras(work->param->data, cardParam->gameData, work->heapId);
    work->startUnionView = work->param->shownData->unionView;
    return TRUE;
}

static BOOL TrainerCardSystem_InitView(GameProc *proc, u32 *state, void *param, void *data) {
    TrainerCardSystemWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_TRAINER_CARD, 0x29000);
    work = GFL_ProcInitSubsystem(proc, sizeof(TrainerCardSystemWork), HEAPID_TRAINER_CARD);
    MI_CpuFill8(work, 0, sizeof(TrainerCardSystemWork));
    work->heapId = HEAPID_TRAINER_CARD;
    work->param = param;
    return TRUE;
}

static BOOL TrainerCardSystem_Main(GameProc *proc, u32 *state, void *param, void *data) {
    switch (*state) {
    case TRAINER_CARD_SEQUENCE_START:
        *state = TrainerCardSystem_SequenceStart(data, param);
        break;
    case TRAINER_CARD_SEQUENCE_CARD:
        *state = TrainerCardSystem_SequenceCard(data);
        break;
    case TRAINER_CARD_SEQUENCE_CARD_WAIT:
        *state = TrainerCardSystem_SequenceCardWait(data);
        break;
    case TRAINER_CARD_SEQUENCE_GREETING:
        *state = TrainerCardSystem_SequenceGreeting(data);
        break;
    case TRAINER_CARD_SEQUENCE_GREETING_WAIT:
        *state = TrainerCardSystem_SequenceGreetingWait(data);
        break;
    case TRAINER_CARD_SEQUENCE_OTHER:
        *state = TrainerCardSystem_SequenceOther(data);
        break;
    case TRAINER_CARD_SEQUENCE_OTHER_WAIT:
        *state = TrainerCardSystem_SequenceOtherWait(data);
        break;
    case TRAINER_CARD_SEQUENCE_MEDAL:
        *state = TrainerCardSystem_SequenceMedal(data);
        break;
    case TRAINER_CARD_SEQUENCE_MEDAL_WAIT:
        *state = TrainerCardSystem_SequenceMedalWait(data);
        break;
    case TRAINER_CARD_SEQUENCE_END:
    default:
        return TRUE;
    }
    return FALSE;
}

static BOOL TrainerCardSystem_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    TrainerCardParam *cardParam = param;
    TrainerCardSystemWork *work = data;

    if (cardParam->canEdit) {
        u32 value = PlayerInfo_GetUnionView(GetGameDataPlayerInfo(cardParam->gameData));

        if (work->startUnionView != value) {
            GameBeaconSystem_SetTrainerView(value);
        }
    }
    cardParam->result = work->param->result;
    GFL_HeapFree(work->param->shownData);
    GFL_HeapFree(work->param);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_TRAINER_CARD);
    return TRUE;
}

static BOOL TrainerCardSystem_ExitView(GameProc *proc, u32 *state, void *param, void *data) {
    TrainerCardSystemWork *work = data;

    GFL_HeapFree(work->param);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_TRAINER_CARD);
    return TRUE;
}

static u32 TrainerCardSystem_SequenceStart(TrainerCardSystemWork *work, TrainerCardParam *param) {
    switch (param->appParam) {
    case TRAINER_CARD_START_DEFAULT:
        break;
    case TRAINER_CARD_START_FRONT:
        return TRAINER_CARD_SEQUENCE_CARD;
    case TRAINER_CARD_START_BACK:
        return TRAINER_CARD_SEQUENCE_CARD;
    case TRAINER_CARD_START_BADGES:
        return TRAINER_CARD_SEQUENCE_OTHER;
    }
    return TRAINER_CARD_SEQUENCE_CARD;
}

static u32 TrainerCardSystem_SequenceCard(TrainerCardSystemWork *work) {
    if (work->procManager == NULL) {
        work->procManager = CreateGameProcManager(work->heapId);
    }
    QueueGameProc(work->procManager, OVERLAY_NONE, &TRAINER_CARD_SCREEN_PROC_FUNCTIONS, work->param);
    return TRAINER_CARD_SEQUENCE_CARD_WAIT;
}

static u32 TrainerCardSystem_SequenceCardWait(TrainerCardSystemWork *work) {
    if (!TrainerCardSystem_UpdateProcManager(&work->procManager)) {
        return TRAINER_CARD_SEQUENCE_CARD_WAIT;
    }
    if (work->param->next == TRAINER_CARD_NEXT_GREETING) {
        return TRAINER_CARD_SEQUENCE_GREETING;
    }
    if (work->param->next == TRAINER_CARD_NEXT_BADGES) {
        return TRAINER_CARD_SEQUENCE_OTHER;
    }
    if (work->param->next == TRAINER_CARD_NEXT_MEDALS) {
        return TRAINER_CARD_SEQUENCE_MEDAL;
    }
    return TRAINER_CARD_SEQUENCE_END;
}

static u32 TrainerCardSystem_SequenceGreeting(TrainerCardSystemWork *work) {
    if (work->procManager == NULL) {
        work->procManager = CreateGameProcManager(work->heapId);
    }
    work->greeting.save = GameData_GetSaveControl(work->param->gameData);
    QueueGameProc(work->procManager, OVERLAY_ID(185), &EASY_CHAT_SELECT_PROC_FUNCTIONS, &work->greeting);
    return TRAINER_CARD_SEQUENCE_GREETING_WAIT;
}

static u32 TrainerCardSystem_SequenceGreetingWait(TrainerCardSystemWork *work) {
    CGearSave *cgear;

    if (!TrainerCardSystem_UpdateProcManager(&work->procManager)) {
        return TRAINER_CARD_SEQUENCE_GREETING_WAIT;
    }
    if (work->greeting.result != NULL) {
        cgear = getCGearDataBlkAddress(GameData_GetSaveControl(work->param->gameData));
        work->param->shownData->greeting = *work->greeting.result;
        CGearPhrases_Set(cgear, 0, work->greeting.result);
        GameBeaconSystem_SetCGearRecord(work->greeting.result);
    }
    return TRAINER_CARD_SEQUENCE_CARD;
}

static u32 TrainerCardSystem_SequenceOther(TrainerCardSystemWork *work) {
    if (work->procManager == NULL) {
        work->procManager = CreateGameProcManager(work->heapId);
    }
    work->greeting.save = GameData_GetSaveControl(work->param->gameData);
    QueueGameProc(work->procManager, OVERLAY_ID(185), &BADGE_VIEW_PROC_FUNCTIONS, work->param);
    return TRAINER_CARD_SEQUENCE_OTHER_WAIT;
}

static u32 TrainerCardSystem_SequenceOtherWait(TrainerCardSystemWork *work) {
    if (!TrainerCardSystem_UpdateProcManager(&work->procManager)) {
        return TRAINER_CARD_SEQUENCE_OTHER_WAIT;
    }
    if (work->param->next == TRAINER_CARD_NEXT_CARD) {
        return TRAINER_CARD_SEQUENCE_CARD;
    }
    return TRAINER_CARD_SEQUENCE_END;
}

void TrainerCardData_FillExtras(TrainerCardData *data, GameData *gameData, HeapID heapId) {
    SaveControl *save;
    MedalBox *box;
    WorldTournamentSave *worldTournament;
    JoinAvenueInfo *avenue;
    GameRecords *records;
    FunfestSave *funfest;
    EventWork *eventWork;
    u32 wins = 0;
    u32 i;
    u8 year;
    u8 month;
    u8 day;

    save = GameData_GetSaveControl(gameData);
    box = SaveControl_GetMedalBox(save);
    worldTournament = TrialHouseSave_GetWorldTournamentSave(save);
    avenue = JoinAvenue_GetInfo(SaveControl_GetJoinAvenue(save));
    records = getTrainerCardInfoBlkAddress(save);
    funfest = FunfestRecords_GetFromSave(save);
    data->lastMedal = MedalBox_GetLastMedal(box);
    data->medalCount = MedalBox_GetObtainedCount(box, 0);
    data->medalRank = MedalBox_GetRank(box);
    if (data->lastMedal < 0xff) {
        MedalBox_GetMedalDate(box, data->lastMedal, &year, &month, &day);
        data->medalYear = year;
        data->medalMonth = month;
        data->medalDay = day;
    }
    for (i = 0; i < 29; i++) {
        wins += WorldTournamentSave_GetCount(worldTournament, i);
    }
    if (wins > 9999) {
        wins = 9999;
    }
    data->pwtWins = wins;
    data->movieShoots = RecordGet(records, 0x83);
    JoinAvenue_GetParam(avenue, JOIN_AVENUE_INFO_NAME, data->avenueName);
    data->recommendedCustomers = RecordGet(records, 0x7f);
    data->funfestMissions = FunfestRecords_GetCompleted(funfest);
    eventWork = GameData_GetEventWork(gameData);
    if (data->pwtWins != 0) {
        data->showPwtWins = TRUE;
    }
    if (EventWork_FlagGet(eventWork, 0x986) == TRUE) {
        data->showFunfestMissions = TRUE;
        data->showPassPowers = TRUE;
    }
    if (data->movieShoots != 0) {
        data->showMovieShoots = TRUE;
    }
    if (data->recommendedCustomers != 0) {
        data->showAvenue = TRUE;
    }
}

static u32 TrainerCardSystem_SequenceMedal(TrainerCardSystemWork *work) {
    // Read but unused
    MedalBox *box = SaveControl_GetMedalBox(GameData_GetSaveControl(work->param->gameData));

    if (work->procManager == NULL) {
        work->procManager = CreateGameProcManager(work->heapId);
    }
    work->medal.mode = 1;
    work->medal.heapId = work->heapId;
    work->medal.name = GFL_StringBufCreate(16, work->heapId);
    GFL_StringBufLoadString(work->medal.name, work->param->shownData->name);
    work->medal.medal = work->param->data->lastMedal;
    work->medal.medalCount = work->param->data->medalCount;
    work->medal.rank = work->param->data->medalRank;
    work->medal.year = work->param->data->medalYear;
    work->medal.month = work->param->data->medalMonth;
    work->medal.day = work->param->data->medalDay;
    QueueGameProc(work->procManager, OVERLAY_ID(187), &MedalInfo_ProcFunctions, &work->medal);
    return TRAINER_CARD_SEQUENCE_MEDAL_WAIT;
}

static u32 TrainerCardSystem_SequenceMedalWait(TrainerCardSystemWork *work) {
    if (!TrainerCardSystem_UpdateProcManager(&work->procManager)) {
        return TRAINER_CARD_SEQUENCE_MEDAL_WAIT;
    }
    GFL_StringBufFree(work->medal.name);
    if (work->medal.result == 1) {
        work->param->result = 1;
        return TRAINER_CARD_SEQUENCE_END;
    }
    return TRAINER_CARD_SEQUENCE_CARD;
}

// Adds up a row of the records, up to max
static u32 TrainerCardData_SumRecords(GameRecords *records, u32 row, u32 max) {
    u32 sum = 0;
    int i;

    for (i = 0; i < 7; i++) {
        if (TRAINER_CARD_RECORD_SUMS[row][i] == 0) {
            break;
        }
        sum += RecordGet(records, TRAINER_CARD_RECORD_SUMS[row][i]);
        if (sum > max) {
            sum = max;
        }
    }
    return sum;
}

void TrainerCardData_Fill(TrainerCardData *data, GameData *gameData, BOOL isSnapshot, BOOL canEdit, HeapID heapId) {
    RTCDate date;
    RTCTime time;
    u8 passPowerFlags[2];
    SaveControl *save = GameData_GetSaveControl(gameData);
    TimeSigSave *timeSig = getTimeSigBlkAddress(save);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    TrainerCardSave *card = getTrainerCardDataBlkAddress(gameData);
    AdventureTime *adventureTime = getSaveAdventureTimeBlock(save);
    GameRecords *records = getTrainerCardInfoBlkAddress(save);
    CGearSave *cgear = CGearPhrases_GetBlock(save);
    PokemonDexSave *pokedex = GameData_GetPokedex(gameData);
    HighLinkSave *highLink;
    PassPowerData *passPowerData;
    u8 i;
    u8 bit;

    if (!PlayerInfo_IsNameEmpty(playerInfo)) {
        MIi_CpuCopy16(GetPlayerName(playerInfo), data->name, sizeof(data->name));
    } else {
        data->name[0] = 'N';
        data->name[1] = 'o';
        data->name[2] = 'N';
        data->name[3] = 'a';
        data->name[4] = 'm';
        data->name[5] = 'e';
        data->name[6] = GFL_StringBufGetTerminator();
    }
    data->stars = TrainerCard_CountStars(gameData);
    data->gender = getTrainerGender(playerInfo);
    data->trainerId = getIDAsUInt(playerInfo);
    data->money = getCash(card);
    data->badges = 0;
#ifdef BLACK2
    data->version = VERSION_BLACK2;
#else
    data->version = VERSION_WHITE2;
#endif
    for (i = 0, bit = 1; i < 8; bit <<= 1, i++) {
        if (isBadgeObtained(card, i) == TRUE) {
            data->badges |= bit;
        }
    }
    if (isSnapshot == TRUE) {
        PlayTime *playTime = (PlayTime *)GameData_GetPlayTime(gameData);

        data->unionView = PlayerInfo_GetUnionView(playerInfo);
        data->isOwn = FALSE;
        data->playTime = NULL;
        data->playHours = PlayTime_GetHours(playTime);
        data->playMinutes = PlayTime_GetMinutes(playTime);
    } else {
        data->unionView = PlayerInfo_GetUnionView(playerInfo);
        data->isOwn = TRUE;
        data->playTime = (PlayTime *)GameData_GetPlayTime(gameData);
    }
    data->personality = TimeSigSave_GetPersonality(timeSig);
    data->signBlinks = TimeSigSave_GetSignBlinks(timeSig);
    CGearPhrases_Get(cgear, 0, &data->greeting);
    RTC_ConvertSecondToDateTime(&date, &time, adventureTime->startSeconds);
    data->startYear = date.year;
    data->startMonth = date.month;
    data->startDay = date.day;
    if (adventureTime->seconds == 0) {
        data->clearYear = 0;
        data->clearMonth = 0;
        data->clearDay = 0;
        data->clearHour = 0;
        data->clearMinute = 0;
    } else {
        RTC_ConvertSecondToDateTime(&date, &time, adventureTime->seconds);
        data->clearYear = date.year;
        data->clearMonth = date.month;
        data->clearDay = date.day;
        data->clearHour = time.hour;
        data->clearMinute = time.minute;
    }
    data->timesLinked = TrainerCardData_SumRecords(records, 0, 999999999);
    data->linkBattles = TrainerCardData_SumRecords(records, 1, 999999999);
    data->linkBattleWins = TrainerCardData_SumRecords(records, 2, 999999999);
    data->linkBattleLosses = TrainerCardData_SumRecords(records, 3, 999999999);
    data->linkTrades = TrainerCardData_SumRecords(records, 4, 999999999);
    data->wildEncounters = TrainerCardData_SumRecords(records, 5, 999999999);
    data->trainersBattled = TrainerCardData_SumRecords(records, 6, 999999999);
    data->passerbyCount = TrainerCard_GetPasserbyCount(card);
    data->feelingChecks = TrainerCardData_SumRecords(records, 7, 9999);
    highLink = getHighLinkBlockAddress(save);
    passPowerData = PassPowerData_Create(heapId);
    HighLinkSave_GetSpecialFlags(highLink, passPowerFlags, 2);
    data->passPowerCount =
        GetUnlockedPassPowerCount(passPowerData, GameData_GetMyPassPowerLevels(gameData), passPowerFlags);
    PassPowerData_Free(passPowerData);
    data->musicalPerformances = TrainerCardData_SumRecords(records, 8, 9999);
    data->paletteParkHighScore = TrainerGameInfo_GetPaletteParkHighScore(card);
    data->battleTestHighScore = RecordGetTrialHousePoints(records);
    data->battleTestRank = RecordGetTrialHouseRank(records);
    data->cgearOn = CGearSettings_IsOn(CGearSettings_GetFromGameData(gameData));
    if (data->musicalPerformances != 0) {
        data->showMusicals = TRUE;
    }
    if (RecordGet(records, 0x78) != 0) {
        data->showPalettePark = TRUE;
    }
    if (RecordGet(records, 0x79) != 0) {
        data->showBattleTest = TRUE;
    }
    if (EventWork_FlagGet(GameData_GetEventWork(gameData), 0x962) == TRUE) {
        data->hasPokedex = TRUE;
    } else {
        data->hasPokedex = FALSE;
    }
    data->seenCount = countSeenDexPokes(pokedex, heapId);
    data->hasSignature = TimeSigSave_HasSignature(timeSig);
    MI_CpuCopy8(TimeSigSave_GetSignature(timeSig), data->signature, sizeof(data->signature));
    data->canEdit = canEdit;
}

TrainerCardParam *TrainerCardParam_Create(GameData *gameData, HeapID heapId, BOOL canEdit) {
    TrainerCardParam *param = GFL_HeapAllocate(heapId, sizeof(TrainerCardParam), TRUE, "trcard_sys.c", 975);

    MI_CpuFill8(param, 0, sizeof(TrainerCardParam));
    param->shownData = NULL;
    param->gameData = gameData;
    param->next = TRAINER_CARD_NEXT_END;
    param->canEdit = canEdit;
    return param;
}

TrainerCardParam *TrainerCardParam_CreateView(GameData *gameData, TrainerCardData *data, HeapID heapId) {
    TrainerCardParam *param = GFL_HeapAllocate(heapId, sizeof(TrainerCardParam), TRUE, "trcard_sys.c", 1000);

    param->data = data;
    param->shownData = data;
    param->gameData = gameData;
    param->next = TRAINER_CARD_NEXT_END;
    data->canEdit = FALSE;
    param->shownData->isOtherCard = TRUE;
    return param;
}

// The stars on the card
u32 TrainerCard_CountStars(GameData *gameData) {
    u32 stars = 0;
    SaveControl *save = GameData_GetSaveControl(gameData);
    // Read but unused
    BSubwayScoreData *battleSubway = GameData_GetBSubwayScoreData(gameData);
    MusicalSave *musical = getMusicalInfoBlkAddress(gameData);
    PassPowerLevel *levels = GameData_GetMyPassPowerLevels(gameData);
    PokestarSave *pokestar = PokestarSave_Get(gameData);
    WorldTournamentSave *worldTournament = TrialHouseSave_GetWorldTournamentSave(save);

    if (EventWork_FlagGet(GameData_GetEventWork(gameData), 0x960)) {
        stars++;
    }
    if (PokemonDex_IsCompleteNational(GameData_GetPokedex(gameData))) {
        stars++;
    }
    if (PassPowerLevel_GetWhite(levels) >= 30 && PassPowerLevel_GetBlack(levels) >= 30) {
        stars++;
    }
    if (WorldTournamentSave_GetCount(worldTournament, 17) != 0) {
        stars++;
    }
    if ((int)PokestarSave_CountFlags(pokestar, POKESTAR_FLAG_LIST_UNLOCKED) >= POKESTAR_MOVIE_COUNT) {
        stars++;
    }
    return stars;
}

u16 TrainerCardData_GetMedalCount(TrainerCardData *data) {
    return data->medalCount;
}

u8 TrainerCardData_GetMedalRank(TrainerCardData *data) {
    return data->medalRank;
}
