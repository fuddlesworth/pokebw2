// The ROM names this file pokemontrade_save.c.
#include "types.h"
#include "communication/pokemon_trade/pokemon_trade_2d.h"
#include "communication/pokemon_trade/pokemon_trade_3d.h"
#include "communication/pokemon_trade/pokemon_trade_local.h"
#include "communication/pokemon_trade/pokemon_trade_message.h"
#include "communication/pokemon_trade/pokemon_trade_proc.h"
#include "communication/pokemon_trade/pokemon_trade_save.h"
#include "communication/pokemon_trade/pokemon_trade_touch_bar.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "constants/version.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/text/text_message_data.h"
#include "pml/pml_chatot_voice.h"
#include "pml/pml_country_region.h"
#include "pml/pml_evolution.h"
#include "pml/pml_item.h"
#include "pml/pml_met_data.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_mail.h"
#include "system/player/player_medal_box.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_net.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/pokemon_trade.h"

// Writing the trade to the save: the copies of what it changes, kept to restore if the save fails, the trade itself,
// the evolution it may start and the saving between the two machines

static void PokemonTradeSave_SetWaitCounter(PokemonTradeWork *work, int timer);
static void PokemonTradeSave_PopBgmFadeIn60(PokemonTradeWork *work);
static void PokemonTradeSave_PopBgm(PokemonTradeWork *work);
static void PokemonTradeSave_PopBgmFadeIn24(PokemonTradeWork *work);
static void PokemonTradeSave_StepEventMessage1(PokemonTradeWork *work);
static void PokemonTradeSave_StepEventMessage2(PokemonTradeWork *work);
static void PokemonTradeSave_StepWaitFade1(PokemonTradeWork *work);
static void PokemonTradeSave_StepWaitFade2(PokemonTradeWork *work);
static void PokemonTradeSave_StepWaitSyncRange(PokemonTradeWork *work);
static void PokemonTradeSave_SendTradeSummary(PokemonTradeWork *work);
static void *PokemonTradeSave_BackupSurvey(GameData *gameData, HeapID heapId);
static void PokemonTradeSave_RestoreSaveControl(GameData *gameData, void *copy);
static void *PokemonTradeSave_BackupPokedex(GameData *gameData, HeapID heapId);
static void PokemonTradeSave_RestorePokedex(GameData *gameData, void *copy);
static void *PokemonTradeSave_BackupPlayersMet(GameData *gameData, HeapID heapId);
static void PokemonTradeSave_RestoreBlock1F(GameData *gameData, void *copy);
static void PokemonTradeSave_FreeBackups(void *work);
static void PokemonTradeSave_RestoreBackups(PokemonTradeWork *work);
static BOOL PokemonTradeSave_ConsumeChatotVoice(PokemonTradeWork *work, PokemonParty *party, int slot);
static void PokemonTradeSave_ApplyTradeResult(PokemonTradeWork *work);
static void PokemonTradeSave_StepAfterTrade(PokemonTradeWork *work);
static void PokemonTradeSave_StepWaitEvolutionMessage(PokemonTradeWork *work);
static void PokemonTradeSave_StepRegisterReceived(PokemonTradeWork *work);
static void PokemonTradeSave_StepCheckEvolution(PokemonTradeWork *work);
static void PokemonTradeSave_StepBeginSyncRange24(PokemonTradeWork *work);
static void PokemonTradeSave_StepWaitSyncRange24(PokemonTradeWork *work);
static void PokemonTradeSave_StepStartSave(PokemonTradeWork *work);
static void PokemonTradeSave_StepWaitSaveDone(PokemonTradeWork *work);
static void PokemonTradeSave_StepBeginWipeOut(PokemonTradeWork *work);
static void PokemonTradeSave_StepRebuildSceneAfterWipe(PokemonTradeWork *work);

static void PokemonTradeSave_SetWaitCounter(PokemonTradeWork *work, int timer) {
    work->timer = timer;
}

static void PokemonTradeSave_PopBgmFadeIn60(PokemonTradeWork *work) {
    if (work->bgmCount != 0) {
        GFL_SoundBGMPop();
        work->bgmCount--;
        GFL_SoundBGMSetPaused(FALSE);
        GFL_SoundBGMFadeIn(60);
    }
}

static void PokemonTradeSave_PopBgm(PokemonTradeWork *work) {
    GFL_SoundBGMPop();
    work->bgmCount--;
}

static void PokemonTradeSave_PopBgmFadeIn24(PokemonTradeWork *work) {
    GFL_SoundBGMPop();
    work->bgmCount--;
    GFL_SoundBGMSetPaused(FALSE);
    GFL_SoundBGMFadeIn(24);
}

// After the trade's animation
void PokemonTradeSave_ResetCellActorAndBeginEvent(PokemonTradeWork *work) {
    CellActorUnit_Delete(work->cellActorUnit);
    CellActorSystem_Delete();
    PokemonTrade2D_InitCellActorSystemSub(work);
    work->cellActorUnit = CellActorUnit_Create(340, 0, work->heapId);
    if (work->type == 5) {
        PokemonTradeSave_PopBgmFadeIn60(work);
        work->param->next = 3;
        PokemonTrade_SetState(work, PokemonTrade_FadeOutToEnd);
        return;
    }
    if (work->type == TRADE_TYPE_GTS_DEPOSIT) {
        PokemonTradeSave_PopBgmFadeIn60(work);
        work->param->next = 3;
        PokemonTrade_SetState(work, NULL);
        return;
    }
    PokemonTradeSave_CreateMessageResources(work);
    GFL_SoundBGMSetPaused(TRUE);
    GFL_SoundBGMPush();
    work->bgmCount++;
    GFL_SoundBGMFadeOut(6);
    work->timer = 0;
    PokemonTrade_SetState(work, PokemonTradeSave_StepEventMessage1);
}

static void PokemonTradeSave_StepEventMessage1(PokemonTradeWork *work) {
    PartyPkm *pkm;
    if (work->timer >= 6) {
        GFL_SoundBGMPlay(SEQ_ME_POKEGET, 0xffff);
        GFL_SoundBGMFadeIn(6);
        if (work->type == TRADE_TYPE_GTS_WITHDRAW) {
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_TakenOut, work->stringBufferTemplate);
        } else if (work->type == TRADE_TYPE_GTS_TRADE) {
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_SentOver_2,
                                            work->stringBufferTemplate);
        } else if (work->recvPkmReturns != 0) {
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_CameBackFrom,
                                            work->stringBufferTemplate);
        } else {
            GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_SentOver, work->stringBufferTemplate);
        }
        if (PokemonTrade_IsNegotiationType(work)) {
            pkm = PokemonTrade_GetPkm(work, 0);
        } else {
            pkm = PokemonTrade_GetPkm(work, 1);
        }
        loadPokemonNicknameToStringBuffer(work->wordSet, 1, pkm);
        copyVarForText(work->wordSet, 0, work->partnerInfo);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, work->stringBufferTemplate);
        work->cursorImage = LoadCursorImageEndOfHeap(6, 15, 0, work->heapId);
        PokemonTradeSave_OpenMessageWindowAtPosition(work, TRUE, 0);
        PokemonTradeSave_SetWaitCounter(work, 0);
        GFL_BGSystemSetBGEnabled(6, TRUE);
        work->timer = 0;
        PokemonTrade_SetState(work, PokemonTradeSave_StepEventMessage2);
    }
}

static void PokemonTradeSave_StepEventMessage2(PokemonTradeWork *work) {
    PartyPkm *pkm;
    if (work->timer >= 200) {
        if (PokemonTrade_IsNegotiationType(work)) {
            pkm = PokemonTrade_GetPkm(work, 0);
        } else {
            pkm = PokemonTrade_GetPkm(work, 1);
        }
        loadPokemonNicknameToStringBuffer(work->wordSet, 1, pkm);
        copyVarForText(work->wordSet, 0, work->partnerInfo);
        if (work->type != TRADE_TYPE_GTS_WITHDRAW && work->type != TRADE_TYPE_GTS_TRADE) {
            if (work->recvPkmReturns != 0) {
                GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_WelcomeBack,
                                                work->stringBufferTemplate);
                GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, work->stringBufferTemplate);
                PokemonTradeSave_OpenMessageWindowAtPosition(work, TRUE, 0);
            } else {
                GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_TakeGoodCare,
                                                work->stringBufferTemplate);
                GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, work->stringBufferTemplate);
                PokemonTradeSave_OpenMessageWindowAtPosition(work, TRUE, 0);
            }
        }
        PokemonTrade_SetState(work, PokemonTradeSave_StepWaitFade1);
    }
}

static void PokemonTradeSave_StepWaitFade1(PokemonTradeWork *work) {
    if (work->timer >= 270) {
        PokemonTradeSave_PopBgmFadeIn24(work);
        PokemonTrade_SetState(work, PokemonTradeSave_StepWaitFade2);
    }
}

static void PokemonTradeSave_StepWaitFade2(PokemonTradeWork *work) {
    if (work->timer >= 420) {
        PokemonTradeSave_SetWaitCounter(work, 0);
        PokemonTrade_SetState(work, PokemonTradeSave_StepAfterTrade);
    }
}

static void PokemonTradeSave_StepWaitSyncRange(PokemonTradeWork *work) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x17, 8)) {
        PokemonTrade_SetState(work, PokemonTradeSave_StepRegisterReceived);
    }
}

// Sends this player's profile, with the Pokémon traded, for the other machine's records
static void PokemonTradeSave_SendTradeSummary(PokemonTradeWork *work) {
    UnityTowerVisitor profile;
    UnityTowerSurveySave *survey = getUnityTower_SurveySaveBlkAddrress(GameData_GetSaveControl(work->gameData));
    PartyPkm *sent;
    PartyPkm *received;
    if (PokemonTrade_IsNegotiationType(work)) {
        sent = PokemonTrade_GetPkm(work, 0);
        received = PokemonTrade_GetPkm(work, 1);
    } else {
        sent = PokemonTrade_GetPkm(work, 1);
        received = PokemonTrade_GetPkm(work, 0);
    }
    PlayerInfo_Copy(GetGameDataPlayerInfo(work->gameData), &profile.info);
    if (PokemonParty_GetParam(sent, PKM_PARAM_IS_EGG, NULL)) {
        profile.sentSpecies = SPECIES_EGG;
    } else {
        profile.sentSpecies = PokemonParty_GetParam(sent, PKM_PARAM_SPECIES, NULL);
    }
    if (PokemonParty_GetParam(received, PKM_PARAM_IS_EGG, NULL)) {
        profile.receivedSpecies = SPECIES_EGG;
    } else {
        profile.receivedSpecies = PokemonParty_GetParam(received, PKM_PARAM_SPECIES, NULL);
    }
    profile.hobby = getPlayerSurveys(survey);
    profile.countryCount = UnityTower_GetCountryCount(survey);
    profile.ratingLevel = UnityTower_GetRatingLevel(survey);
    if (PokemonTrade_IsNetwork(work)) {
        if (GFL_NetSendCommand(NetHandle_GetOwn(), TRADE_NET_COMMAND_PROFILE, sizeof(profile), &profile)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x17, 8);
            PokemonTrade_SetState(work, PokemonTradeSave_StepWaitSyncRange);
        }
    } else {
        PokemonTrade_SetState(work, PokemonTradeSave_StepBeginWipeOut);
    }
}

// GFLib's GFL_STD_MemCopy, an inline over the copy: the box's copy reads its destination before the call that gives
// the source
static inline void GFL_STD_MemCopy(const void *src, void *dest, u32 size) {
    MI_CpuCopy8(src, dest, size);
}

// The copies of the mail and of the records are inlined, and not `static`: each has a file name string of its own
// in `.data`, ahead of the one the file's other allocations share, which MWCC gives only to an external inline
inline void *BackupMail(GameData *gameData, HeapID heapId) {
    void *copy = GFL_HeapAllocate(heapId, MailBox_GetSize(), FALSE, "pokemontrade_save.c", 370);
    u32 size = MailBox_GetSize();
    GFL_STD_MemCopy(MailBox_GetFromGameData(gameData), copy, size);
    return copy;
}

inline void *BackupRecords(GameData *gameData, HeapID heapId) {
    void *copy = GFL_HeapAllocate(heapId, GameRecords_GetSize(), FALSE, "pokemontrade_save.c", 401);
    u32 size = GameRecords_GetSize();
    GFL_STD_MemCopy(GameData_GetRecords(gameData), copy, size);
    return copy;
}

static void *PokemonTradeSave_BackupSurvey(GameData *gameData, HeapID heapId) {
    SaveControl *save = GameData_GetSaveControl(gameData);
    void *copy = GFL_HeapAllocate(heapId, UnityTower_GetSurveySaveSize(), FALSE, "pokemontrade_save.c", 431);
    u32 size = UnityTower_GetSurveySaveSize();
    MI_CpuCopy8(getUnityTower_SurveySaveBlkAddrress(save), copy, size);
    return copy;
}

static void PokemonTradeSave_RestoreSaveControl(GameData *gameData, void *copy) {
    MI_CpuCopy8(copy, getUnityTower_SurveySaveBlkAddrress(GameData_GetSaveControl(gameData)),
                UnityTower_GetSurveySaveSize());
    GFL_HeapFree(copy);
}

static void *PokemonTradeSave_BackupPokedex(GameData *gameData, HeapID heapId) {
    void *copy = GFL_HeapAllocate(heapId, getSizeofPokedexData(), FALSE, "pokemontrade_save.c", 460);
    u32 size = getSizeofPokedexData();
    MI_CpuCopy8(GameData_GetPokedex(gameData), copy, size);
    return copy;
}

static void PokemonTradeSave_RestorePokedex(GameData *gameData, void *copy) {
    MI_CpuCopy8(copy, GameData_GetPokedex(gameData), getSizeofPokedexData());
    GFL_HeapFree(copy);
}

static void *PokemonTradeSave_BackupPlayersMet(GameData *gameData, HeapID heapId) {
    void *copy = GFL_HeapAllocate(heapId, PalettePadFriendList_GetSize(), FALSE, "pokemontrade_save.c", 489);
    u32 size = PalettePadFriendList_GetSize();
    MI_CpuCopy8(GameData_GetPalettePadFriendList(gameData), copy, size);
    return copy;
}

static void PokemonTradeSave_RestoreBlock1F(GameData *gameData, void *copy) {
    MI_CpuCopy8(copy, GameData_GetPalettePadFriendList(gameData), PalettePadFriendList_GetSize());
    GFL_HeapFree(copy);
}

// Frees the copies once the save has gone through
static void PokemonTradeSave_FreeBackups(void *data) {
    PokemonTradeWork *work = data;
    if (work->backup.mail != NULL) {
        GFL_HeapFree(work->backup.mail);
    }
    if (work->backup.records != NULL) {
        GFL_HeapFree(work->backup.records);
    }
    if (work->backup.survey != NULL) {
        GFL_HeapFree(work->backup.survey);
    }
    if (work->backup.pokedex != NULL) {
        GFL_HeapFree(work->backup.pokedex);
    }
    if (work->backup.playersMet != NULL) {
        GFL_HeapFree(work->backup.playersMet);
    }
    if (work->backup.party != NULL) {
        GFL_HeapFree(work->backup.party);
    }
    if (work->backup.box != NULL) {
        GFL_HeapFree(work->backup.box);
    }
    MI_CpuFill8(&work->backup, 0, sizeof(work->backup));
    work->tradeUnsaved = 0;
}

// Restores what the trade changed from the copies
static void PokemonTradeSave_RestoreBackups(PokemonTradeWork *work) {
    void *copy;
    if ((copy = work->backup.mail) != NULL) {
        GameData *gameData = work->gameData;
        MailData *block;
        // The save is fetched and left unused, as if the block once came from it
        GameData_GetSaveControl(gameData);
        block = MailBox_GetFromGameData(gameData);
        MI_CpuCopy8(copy, block, MailBox_GetSize());
        GFL_HeapFree(copy);
    }
    if ((copy = work->backup.records) != NULL) {
        GameRecords *records = GameData_GetRecords(work->gameData);
        MI_CpuCopy8(copy, records, GameRecords_GetSize());
        GFL_HeapFree(copy);
    }
    if (work->backup.survey != NULL) {
        PokemonTradeSave_RestoreSaveControl(work->gameData, work->backup.survey);
    }
    if (work->backup.pokedex != NULL) {
        PokemonTradeSave_RestorePokedex(work->gameData, work->backup.pokedex);
    }
    if (work->backup.playersMet != NULL) {
        PokemonTradeSave_RestoreBlock1F(work->gameData, work->backup.playersMet);
    }
    if (work->backup.party != NULL) {
        PokemonParty_Copy(work->backup.party, work->party);
        PlayTime_SetLastSaved(GameData_GetPlayTime(work->gameData), &work->backup.lastSaved);
        GFL_HeapFree(work->backup.party);
        work->backup.party = NULL;
    }
    if (work->backup.box != NULL) {
        u32 size = getSizeofBox();
        MI_CpuCopy8(work->backup.box, BoxSaveAccessor_GetBox(work->boxes, work->param->box), size);
        GFL_HeapFree(work->backup.box);
    }
    if (work->backup.chatot) {
        setChatotPresent(getChatterDataAddress(work->gameData));
    }
    MI_CpuFill8(&work->backup, 0, sizeof(work->backup));
}

// Forgets the Chatot's cry if the only Chatot of the party is traded away
static BOOL PokemonTradeSave_ConsumeChatotVoice(PokemonTradeWork *work, PokemonParty *party, int slot) {
    int chatots = 0;
    int count, i;
    ChatotVoice *chatter = getChatterDataAddress(work->gameData);
    if (!doesChatotExist(chatter)) {
        return FALSE;
    }
    count = PokemonParty_GetPkmCount(party);
    for (i = 0; i < count; i++) {
        if (PokemonParty_GetParam(PokemonParty_GetPkm(party, i), PKM_PARAM_SPECIES, NULL) == SPECIES_CHATOT) {
            chatots++;
        }
    }
    if (chatots != 1) {
        return FALSE;
    }
    if (PokemonParty_GetParam(PokemonParty_GetPkm(party, slot), PKM_PARAM_SPECIES, NULL) == SPECIES_CHATOT) {
        setChatotNotPresent(chatter);
        return TRUE;
    }
    return FALSE;
}

// Trades the Pokémon in the save, keeping copies of what changes
static void PokemonTradeSave_ApplyTradeResult(PokemonTradeWork *work) {
    PartyPkm *pkm;
    GameRecords *records;
    if (!PokemonTrade_IsNegotiationType(work)) {
        work->backup.mail = BackupMail(work->gameData, work->heapId);
        work->backup.records = BackupRecords(work->gameData, work->heapId);
        work->backup.survey = PokemonTradeSave_BackupSurvey(work->gameData, work->heapId);
        work->backup.pokedex = PokemonTradeSave_BackupPokedex(work->gameData, work->heapId);
        work->backup.playersMet = PokemonTradeSave_BackupPlayersMet(work->gameData, work->heapId);
        PlayTime_GetLastSaved(GameData_GetPlayTime(work->gameData), &work->backup.lastSaved);
        if (work->param->box == BoxSaveAccessor_GetAvailableBoxCount(work->boxes)) {
            work->backup.party = PokemonParty_Create(work->heapId);
            PokemonParty_Copy(work->party, work->backup.party);
            work->backup.chatot = PokemonTradeSave_ConsumeChatotVoice(work, work->party, work->param->slot);
        } else {
            u32 size;
            work->backup.box = GFL_HeapAllocate(work->heapId, getSizeofPokemonBox(), FALSE, "pokemontrade_save.c", 640);
            size = getSizeofPokemonBox();
            GFL_STD_MemCopy(BoxSaveAccessor_GetBox(work->boxes, work->param->box), work->backup.box, size);
        }
    } else {
        PokemonTradeParam *param = work->param;
        if (param->box == BoxSaveAccessor_GetAvailableBoxCount(work->boxes)) {
            PokemonTradeSave_ConsumeChatotVoice(work, work->party, param->slot);
        }
        work->tradeUnsaved = 1;
    }
    {
        PokemonTradeParam *param = work->param;
        if (param->box != BoxSaveAccessor_GetAvailableBoxCount(work->boxes)) {
            pkm = PokemonParty_GetPkm(param->party, 0);
            if (PML_ItemIsMail(PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL))) {
                MailData *block = MailBox_GetFromGameData(work->gameData);
                int mailSlot = MailBox_GetFreeSlot(block, 0);
                if (mailSlot != -1) {
                    MailData *mail = CreateMailData(work->heapId);
                    PokemonParty_GetParam(pkm, PKM_PARAM_MAIL, mail);
                    MailBox_SetMail(block, 0, mailSlot, mail);
                    ResetMailData(mail);
                    PokemonParty_SetParam(pkm, PKM_PARAM_MAIL, (u32)mail);
                    PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, 0);
                    GFL_HeapFree(mail);
                }
            }
        }
    }
    {
        u8 country = UnityTowerVisitor_GetCountry(work->partnerInfo);
        u8 province = UnityTowerVisitor_GetProvince(work->partnerInfo);
        u32 validCountry = Country_GetValidCountry(country, province, TrainerInfo_GetRegion(work->partnerInfo));
        u32 validProvince = Country_GetValidRegion(country, province, TrainerInfo_GetRegion(work->partnerInfo));
        if (country != validCountry || province != validProvince) {
            PlayerInfo_SetCountryAndProvince(work->partnerInfo, 0, 0);
        }
    }
    PalettePadFriendList_AddPlayer(GameData_GetPalettePadFriendList(work->gameData), work->partnerInfo);
    {
        // A trade with a game of the other colour
        BOOL medal = FALSE;
        u8 version = PlayerInfo_GetVersion(work->partnerInfo);
#ifdef BLACK2
        if (version == VERSION_WHITE || version == VERSION_WHITE2) {
            medal = TRUE;
        }
#else
        if (version == VERSION_BLACK || version == VERSION_BLACK2) {
            medal = TRUE;
        }
#endif
        if (medal) {
            MedalBox_GiveMedal(SaveControl_GetMedalBox(GameData_GetSaveControl(work->gameData)), 165);
        }
    }
    {
        int i;
        UnityTowerSurveySave *survey = getUnityTower_SurveySaveBlkAddrress(GameData_GetSaveControl(work->gameData));
        PlayerInfo *infos[2];
        infos[0] = work->myInfo;
        infos[1] = work->partnerInfo;
        for (i = 0; i < 2; i++) {
            PlayerInfo *info = infos[i];
            if (info != NULL) {
                u8 country = UnityTowerVisitor_GetCountry(info);
                u8 province = UnityTowerVisitor_GetProvince(info);
                // The region is read and left unused
                TrainerInfo_GetRegion(info);
                if (!UnityTower_GetRegionState(survey, country, province)) {
                    UnityTower_SetRegionState(survey, country, province, TRUE);
                }
            }
        }
    }
    pkm = PokemonParty_GetPkm(work->param->party, 0);
    records = GameData_GetRecords(work->gameData);
    PokemonParty_Recover(pkm);
    if (!PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
        PokemonParty_SetParam(pkm, PKM_PARAM_HAPPINESS, 70);
    }
    if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
        PokemonParty_SetupMetData(pkm, 6, work->myInfo, 30003, work->heapId);
    }
    switch (work->type) {
    case TRADE_TYPE_WIFICLUB:
    case TRADE_TYPE_GTS_NEGOTIATION:
        RecordAddOne(records, 16);
        break;
    case TRADE_TYPE_UNION:
        RecordAddOne(records, 12);
        break;
    case TRADE_TYPE_IRC:
        RecordAddOne(records, 36);
        break;
    }
    addPkmToDex(GameData_GetPokedex(work->gameData), pkm);
    if (work->type == TRADE_TYPE_GTS_NEGOTIATION) {
        PalettePadFriendList_IncrementTradeCount(GameData_GetPalettePadFriendList(work->gameData));
    }
    if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL) == SPECIES_SHAYMIN &&
        PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL) == 1) {
        PokemonParty_ChangeForme(pkm, 0);
        addPkmToDex(GameData_GetPokedex(work->gameData), pkm);
    }
    if (work->param->box == BoxSaveAccessor_GetAvailableBoxCount(work->boxes)) {
        copyPkmIntoPartyBlk(work->party, work->param->slot, pkm);
    } else {
        BoxSaveAccessor_SetPkm(work->boxes, work->param->box, work->param->slot, PokemonParty_ToBoxPkm(pkm));
    }
    switch (work->type) {
    case TRADE_TYPE_WIFICLUB:
        WifiList_AddFriendRecord(GameData_GetWifiList(work->gameData), work->param->friendIndex - 1, 0, 0, 1);
        break;
    case TRADE_TYPE_IRC:
    case TRADE_TYPE_UNION: {
        u32 index;
        if (WifiList_FindFriendByPlayerInfo(GameData_GetWifiList(work->gameData), work->partnerInfo, &index)) {
            WifiList_AddFriendRecord(GameData_GetWifiList(work->gameData), index, 0, 0, 1);
        }
        break;
    }
    }
}

static void PokemonTradeSave_StepAfterTrade(PokemonTradeWork *work) {
    PokemonTrade3D_DeleteMultiCellSpriteSlot(work, 0);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(work, 1);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(work, 2);
    PokemonTrade3D_DeleteMultiCellSpriteSlot(work, 3);
    if (work->type == TRADE_TYPE_IRCDEMO || work->type == TRADE_TYPE_GTS_WITHDRAW ||
        work->type == TRADE_TYPE_GTS_TRADE) {
        work->param->next = 3;
        PokemonTradeSave_PopBgmFadeIn60(work);
        PokemonTrade_SetState(work, PokemonTrade_FadeOutToEnd);
    } else if (work->type == TRADE_TYPE_UNION || work->type == TRADE_TYPE_WIFICLUB ||
               work->type == TRADE_TYPE_GTS_NEGOTIATION) {
        PokemonTrade_SetState(work, PokemonTradeSave_SendTradeSummary);
    } else {
        PokemonTrade_SetState(work, PokemonTradeSave_StepRegisterReceived);
    }
}

static void PokemonTradeSave_StepWaitEvolutionMessage(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work) && work->timer > 180) {
        PokemonTrade_SetState(work, PokemonTradeSave_StepCheckEvolution);
    }
}

// Puts the received Pokémon in the parameter's party, for the event
static void PokemonTradeSave_StepRegisterReceived(PokemonTradeWork *work) {
    PartyPkm *pkm;
    int slot;
    if (PokemonTrade_IsNegotiationType(work)) {
        int index = work->partnerCursor % 3;
        pkm = PokemonTrade_GetPkm(work, 0);
        work->param->box = work->negotiationBox[0][index];
        slot = work->negotiationSlot[0][index];
    } else {
        pkm = PokemonTrade_GetPkm(work, 1);
        work->param->box = work->selectBox;
        slot = work->selectSlot;
    }
    work->param->slot = slot;
    PokemonParty_InitCore(work->param->party, 6);
    PokemonParty_AddPkm(work->param->party, pkm);
    addPkmToDex(GameData_GetPokedex(work->gameData), pkm);
    if (work->param->box != BoxSaveAccessor_GetAvailableBoxCount(work->boxes) &&
        PML_ItemIsMail(PokemonParty_GetParam(PokemonParty_GetPkm(work->param->party, 0), PKM_PARAM_ITEM, NULL))) {
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_MailHeldByPokemon, work->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(work);
        PokemonTrade_SetState(work, PokemonTradeSave_StepWaitEvolutionMessage);
        work->timer = 0;
        return;
    }
    PokemonTrade_SetState(work, PokemonTradeSave_StepCheckEvolution);
}

// Starts the received Pokémon's evolution if it evolves by trade
static void PokemonTradeSave_StepCheckEvolution(PokemonTradeWork *work) {
    if (work->gameData == NULL) {
        PokemonTrade_SetState(work, PokemonTradeSave_StepBeginWipeOut);
    } else {
        if (work->param != NULL) {
            PartyPkm *pkm;
            PartyPkm *other;
            u32 species;
            u32 method;
            if (PokemonTrade_IsNegotiationType(work)) {
                pkm = PokemonTrade_GetPkm(work, 0);
                other = PokemonTrade_GetPkm(work, 1);
            } else {
                pkm = PokemonTrade_GetPkm(work, 1);
                other = PokemonTrade_GetPkm(work, 0);
            }
            species =
                CheckEvolveSpecies(NULL, pkm, 1, (u32)other, GameData_GetSeason(work->gameData), &method, work->heapId);
            if (species != 0) {
                work->param->next = TRADE_NEXT_EVOLVE;
                work->param->evolveSpecies = species;
                work->param->evolveMethod = method;
                PokemonTrade_SetState(work, PokemonTrade_FadeOutToEnd);
                PokemonTradeSave_PopBgm(work);
                return;
            }
        }
        GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_StoppingCommunicationsPleaseWait,
                                        work->stringBuffer);
        PokemonTradeSave_OpenMessageWindowTop(work);
        PokemonTradeSave_ShowTimeIcon(work);
        PokemonTrade_SetState(work, PokemonTradeSave_StepBeginSyncRange24);
    }
    PokemonTradeSave_PopBgmFadeIn60(work);
}

void PokemonTradeSave_StepSaveCancelNotice(PokemonTradeWork *work) {
    PokemonTradeSave_CreateMessageResources(work);
    GFL_MessageDataLoadStringBuffer(work->messageData, PokemonTrade_Text_StoppingCommunicationsPleaseWait,
                                    work->stringBuffer);
    work->cursorImage = LoadCursorImageEndOfHeap(6, 15, 0, work->heapId);
    PokemonTradeSave_OpenMessageWindowTop(work);
    PokemonTradeSave_ShowTimeIcon(work);
    PokemonTradeSave_SetWaitCounter(work, 0);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_NetSetIconScreen(TRUE, work->heapId);
    GFL_FadeSet(3, 16, 0, 2);
    PokemonTrade_SetState(work, PokemonTradeSave_StepBeginSyncRange24);
}

static void PokemonTradeSave_StepBeginSyncRange24(PokemonTradeWork *work) {
    NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x18, 8);
    PokemonTrade_SetState(work, PokemonTradeSave_StepWaitSyncRange24);
}

static void PokemonTradeSave_StepWaitSyncRange24(PokemonTradeWork *work) {
    if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x18, 8)) {
        PokemonTrade_SetState(work, PokemonTradeSave_StepStartSave);
    }
}

static void PokemonTradeSave_StepStartSave(PokemonTradeWork *work) {
    if (PokemonTradeSave_IsMessagePrintDone(work)) {
        if (PokemonTrade_IsNetwork(work)) {
            PokemonTradeSave_ApplyTradeResult(work);
            work->netSave =
                NetSave_CreateWithCallback(work->heapId, work->gameData, PokemonTradeSave_FreeBackups, work);
            PokemonTrade_SetState(work, PokemonTradeSave_StepWaitSaveDone);
        } else {
            PokemonTrade_SetState(work, PokemonTradeSave_StepBeginWipeOut);
        }
    }
}

static void PokemonTradeSave_StepWaitSaveDone(PokemonTradeWork *work) {
    if (NetSave_Update(work->netSave)) {
        PokemonTradeSave_RestoreBackups(work);
        NetSave_Free(work->netSave);
        work->netSave = NULL;
        PokemonTrade_SetState(work, PokemonTradeSave_StepBeginWipeOut);
    }
}

static void PokemonTradeSave_StepBeginWipeOut(PokemonTradeWork *work) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
    work->timer = 0;
    work->tradeUnsaved = 0;
    PokemonTrade_SetState(work, PokemonTradeSave_StepRebuildSceneAfterWipe);
}

static void PokemonTradeSave_StepRebuildSceneAfterWipe(PokemonTradeWork *work) {
    if (work->timer >= 6 && GFL_WipeIsFinished()) {
        if (work->cursorImage != 0) {
            // The library takes the position and size as u16s, which the prototype doesn't say
            GFL_BGSystemFreeCharMemory(6, (u16)work->cursorImage, (u16)(work->cursorImage >> 16));
        }
        work->cursorImage = 0;
        GFL_BGSystemSetEnabledBGsA(0);
        GFL_BGSystemSetEnabledBGsB(0);
        CellActorUnit_Delete(work->cellActorUnit);
        work->cellActorUnit = CellActorUnit_Create(340, 0, work->heapId);
        PokemonTradeSave_CloseMessageWindow(work);
        PokemonTrade2D_ExitSubBgs(work);
        PokemonTrade2D_ExitSummaryBgs(work);
        PokemonTrade2D_SetDisplayConfig(0);
        PokemonTrade2D_SetupSubBgs(work);
        PokemonTrade2D_RegisterIconSpriteResources(work);
        PokemonTrade2D_CreateBoxIconActors(work);
        PokemonTrade2D_CreateBoxWindows(work);
        PokemonTrade2D_LoadBackgroundGfx(work);
        PokemonTrade2D_CreateFontResource(work);
        PokemonTrade2D_LoadMainGfxAndMessageWindow(work);
        PokemonTrade3D_AddUnitAndInit(work, 0);
        GFL_BGSystemSetEnabledBGsA(0x1f);
        GFL_BGSystemSetEnabledBGsB(0x1e);
        PokemonTrade_CreateTouchBar(work);
        GFL_NetSetIconScreen(TRUE, work->heapId);
        work->checkCount = 0;
        PokemonTrade_SetState(work, PokemonTrade_StepResetForNewRound);
    }
}
