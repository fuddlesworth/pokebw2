#include "app/party_list/party_list.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_evolution.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_party.h"
#include "system/net/net_game_beacon.h"
#include "system/net/net_game_comm.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/party_list.h"

// Using an item from the bag on a Pokémon of the party list, and the stats shown after a level up. The ROM doesn't
// name this file; it is named for what it does

// The item effect follows the named fields of ItemParams; the party list treats battle-only boosts as none
// The cure flags packed from ItemParams
#define PARTY_LIST_CURE_SLEEP 0x1
#define PARTY_LIST_CURE_POISON 0x2
#define PARTY_LIST_CURE_BURN 0x4
#define PARTY_LIST_CURE_FREEZE 0x8
#define PARTY_LIST_CURE_PARALYSIS 0x10
#define PARTY_LIST_CURE_CONFUSION 0x20
#define PARTY_LIST_CURE_ALL 0x3f

static u32 PokemonList_GetItemEffect(u16 item);
static BOOL PokemonList_HasEffort(PartyPkm *pkm, u32 param, u16 item);
static void PokemonList_ShowItemMessage(PokemonListWork *work, u32 offset, void (*doneFunction)(PokemonListWork *work));
static void PokemonList_ItemHealDone(PokemonListWork *work);
static void PokemonList_ItemReviveDone(PokemonListWork *work);
static void PokemonList_ItemReviveNext(PokemonListWork *work);
static void PokemonList_ShowPkmMessage(PokemonListWork *work, u32 messageId);
static void PokemonList_ShowStatMessage(PokemonListWork *work, u32 messageId, u16 stat);
static void PokemonList_LevelUpMessageDone(PokemonListWork *work);

// The stats in the order the level up shows them
static const u16 sStatParams[] = {
    PKM_PARAM_MAX_HP, PKM_PARAM_ATTACK, PKM_PARAM_DEFENSE, PKM_PARAM_SP_ATTACK, PKM_PARAM_SP_DEFENSE, PKM_PARAM_SPEED,
};

static u32 PokemonList_GetItemEffect(u16 item) {
    void *data = PML_ItemReadDataFile(item, ITEM_FILE_DATA, HEAPID_PARTY_LIST);
    s32 cures;
    s32 effort;

    if (PML_ItemGetParam(data, ITEM_PARAM_WORK_TYPE) != ITEM_WORK_PARAMS) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_UNUSABLE;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_ATTACK_STAGES) != 0 ||
        PML_ItemGetParam(data, ITEM_PARAM_DEFENSE_STAGES) != 0 ||
        PML_ItemGetParam(data, ITEM_PARAM_SPECIAL_ATTACK_STAGES) != 0 ||
        PML_ItemGetParam(data, ITEM_PARAM_SPECIAL_DEFENSE_STAGES) != 0 ||
        PML_ItemGetParam(data, ITEM_PARAM_SPEED_STAGES) != 0 ||
        PML_ItemGetParam(data, ITEM_PARAM_ACCURACY_STAGES) != 0 ||
        PML_ItemGetParam(data, ITEM_PARAM_CRIT_STAGES) != 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_NONE;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_REVIVE_ALL) != 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_REVIVE_ALL;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_LEVEL_UP) != 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_LEVEL_UP;
    }
    cures = PML_ItemGetParam(data, ITEM_PARAM_SLEEP_HEAL);
    cures += PML_ItemGetParam(data, ITEM_PARAM_POISON_HEAL) << 1;
    cures += PML_ItemGetParam(data, ITEM_PARAM_BURN_HEAL) << 2;
    cures += PML_ItemGetParam(data, ITEM_PARAM_FREEZE_HEAL) << 3;
    cures += PML_ItemGetParam(data, ITEM_PARAM_PARALYSIS_HEAL) << 4;
    cures += PML_ItemGetParam(data, ITEM_PARAM_CONFUSION_HEAL) << 5;
    switch (cures) {
    case PARTY_LIST_CURE_SLEEP:
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_CURE_SLEEP;
    case PARTY_LIST_CURE_POISON:
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_CURE_POISON;
    case PARTY_LIST_CURE_BURN:
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_CURE_BURN;
    case PARTY_LIST_CURE_FREEZE:
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_CURE_FREEZE;
    case PARTY_LIST_CURE_PARALYSIS:
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_CURE_PARALYSIS;
    case PARTY_LIST_CURE_CONFUSION:
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_CURE_CONFUSION;
    case PARTY_LIST_CURE_ALL:
        if (PML_ItemGetParam(data, ITEM_PARAM_HP_RESTORE) != 0) {
            GFL_HeapFree(data);
            return PARTY_LIST_ITEM_EFFECT_RESTORE_HP;
        }
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_CURE_ALL_STATUS;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_INFATUATION_HEAL) != 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_CURE_INFATUATION;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_HP_RESTORE) != 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_RESTORE_HP;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_REVIVE) != 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_REVIVE;
    }
    effort = PML_ItemGetParam(data, ITEM_PARAM_HP_EV);
    if (effort > 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_RAISE_HP_EV;
    }
    if (effort < 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_LOWER_HP_EV;
    }
    effort = PML_ItemGetParam(data, ITEM_PARAM_ATTACK_EV);
    if (effort > 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_RAISE_ATTACK_EV;
    }
    if (effort < 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_LOWER_ATTACK_EV;
    }
    effort = PML_ItemGetParam(data, ITEM_PARAM_DEFENSE_EV);
    if (effort > 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_RAISE_DEFENSE_EV;
    }
    if (effort < 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_LOWER_DEFENSE_EV;
    }
    effort = PML_ItemGetParam(data, ITEM_PARAM_SPEED_EV);
    if (effort > 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_RAISE_SPEED_EV;
    }
    if (effort < 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_LOWER_SPEED_EV;
    }
    effort = PML_ItemGetParam(data, ITEM_PARAM_SPECIAL_ATTACK_EV);
    if (effort > 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_RAISE_SPECIAL_ATTACK_EV;
    }
    if (effort < 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_LOWER_SPECIAL_ATTACK_EV;
    }
    effort = PML_ItemGetParam(data, ITEM_PARAM_SPECIAL_DEFENSE_EV);
    if (effort > 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_RAISE_SPECIAL_DEFENSE_EV;
    }
    if (effort < 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_LOWER_SPECIAL_DEFENSE_EV;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_EVOLVE) != 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_EVOLVE;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_PP_UP) != 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_PP_UP;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_PP_MAX) != 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_PP_MAX;
    }
    if (PML_ItemGetParam(data, ITEM_PARAM_PP_RESTORE) != 0 || PML_ItemGetParam(data, ITEM_PARAM_PP_RESTORE_ALL) != 0) {
        GFL_HeapFree(data);
        return PARTY_LIST_ITEM_EFFECT_RESTORE_PP;
    }
    GFL_HeapFree(data);
    return PARTY_LIST_ITEM_EFFECT_UNUSABLE;
}

// Whether the item is used on one of the Pokémon's moves, which the menu picks
BOOL PokemonList_IsItemForMove(PokemonListWork *work, u16 item) {
    switch (PokemonList_GetItemEffect(item)) {
    case PARTY_LIST_ITEM_EFFECT_PP_UP:
        return TRUE;
    case PARTY_LIST_ITEM_EFFECT_PP_MAX:
        return TRUE;
    case PARTY_LIST_ITEM_EFFECT_RESTORE_PP:
        if (GetItemParam(item, ITEM_PARAM_PP_RESTORE, work->heapId)) {
            return TRUE;
        }
    }
    return FALSE;
}

// Whether the item is used on the whole party at once, as Sacred Ash is
BOOL PokemonList_IsItemForParty(PokemonListWork *work, u16 item) {
    if (GetItemParam(item, ITEM_PARAM_REVIVE_ALL, work->heapId)) {
        return TRUE;
    }
    return FALSE;
}

// The first Pokémon of the party that the item can be used on, or -1
s32 PokemonList_FindItemTarget(PokemonListWork *work) {
    u8 count = PokemonParty_GetPkmCount(work->param->party);
    u8 i;

    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(work->param->party, i);

        if (StatusRecover_CanUseItem(pkm, work->param->item, 0, work->heapId) == TRUE) {
            return i;
        }
    }
    return -1;
}

// The message of the menu that picks a move for the item
u32 PokemonList_GetItemMenuMessage(PokemonListWork *work, u16 item) {
    switch (PokemonList_GetItemEffect(item)) {
    case PARTY_LIST_ITEM_EFFECT_PP_UP:
    case PARTY_LIST_ITEM_EFFECT_PP_MAX:
        return PartyList_Text_BoostPpWhichMove;
    case PARTY_LIST_ITEM_EFFECT_RESTORE_PP:
        return PartyList_Text_RestoreWhichMove;
    }
    return PartyList_Text_RestoreWhichMove;
}

// Changes Arceus's type to the plate it holds
void PokemonList_UpdateArceusForm(PokemonListWork *work, PartyPkm *pkm, u16 item) {
    if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL) == SPECIES_ARCEUS) {
        u32 form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
        u16 type = _getTypeForPlate(item);

        if (form != type) {
            PokemonParty_ChangeForme(pkm, type);
        }
    }
}

// Changes Genesect's form to the drive it holds
void PokemonList_UpdateGenesectForm(PokemonListWork *work, PartyPkm *pkm, u16 item) {
    if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL) == SPECIES_GENESECT) {
        u32 form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
        u32 driveForm = PML_ItemGetGenesectDriveForme(item);

        if (form != driveForm) {
            PokemonParty_ChangeForme(pkm, driveForm);
        }
    }
}

// Shows message 0x52 + offset with the item's name
static void PokemonList_ShowItemMessage(PokemonListWork *work, u32 offset,
                                        void (*doneFunction)(PokemonListWork *work)) {
    work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
    PokemonListMessage_CreateWordSet(work, work->message);
    PokemonListMessage_SetItemName(work, work->message, 0, work->param->item);
    PokemonList_ShowMessage(work, offset + PartyList_Text_WontHaveAnyEffect, TRUE, doneFunction);
    PokemonListMessage_FreeWordSet(work, work->message);
}

// The item had no effect: the list ends
void PokemonList_ShowItemUselessExit(PokemonListWork *work) {
    PokemonList_ShowItemMessage(work, PARTY_LIST_ITEM_MESSAGE_NO_EFFECT, PokemonList_MessageDoneExit);
}

void PokemonList_ShowItemUseless(PokemonListWork *work) {
    PokemonList_ShowItemMessage(work, PARTY_LIST_ITEM_MESSAGE_NO_EFFECT, PokemonList_MessageDoneSelect);
}

void PokemonList_ShowItemMessageSelect(PokemonListWork *work, u32 offset) {
    PokemonList_ShowItemMessage(work, offset, PokemonList_MessageDoneSelect);
}

// Shows what the item did, and returns its effect
u32 PokemonList_ShowItemResult(PokemonListWork *work, u32 move) {
    u32 effect = PokemonList_GetItemEffect(work->param->item);

    switch (effect) {
    case PARTY_LIST_ITEM_EFFECT_REVIVE_ALL:
        work->state = PARTY_LIST_STATE_HP_CHANGE_START;
        work->previousHp = PokemonListPlate_GetHp(work, work->plates[work->cursorPos]);
        work->hpDoneFunction = PokemonList_ItemReviveDone;
        break;
    case PARTY_LIST_ITEM_EFFECT_LEVEL_UP: {
        u32 level = PokemonParty_GetLevel(work->pkm);
        StringBuf *name;
        u8 i;

        PokemonListMessage_CreateWordSet(work, work->message);
        PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
        PokemonListMessage_SetNumber(work, work->message, 1, level + 1, 3);
        PokemonList_ShowMessage(work, PartyList_Text_ElevatedLv, TRUE, PokemonList_LevelUpMessageDone);
        PokemonListMessage_FreeWordSet(work, work->message);
        name = GFL_StringBufCreate(12, work->heapId);
        PokemonParty_GetParam(work->pkm, PKM_PARAM_NICKNAME, name);
        GameBeaconSystem_SendNickname(name);
        GFL_StringBufFree(name);
        for (i = 0; i < STAT_COUNT; i++) {
            work->previousStats[i] = PokemonParty_GetParam(work->pkm, sStatParams[i], NULL);
        }
        break;
    }
    case PARTY_LIST_ITEM_EFFECT_CURE_SLEEP:
        PokemonList_ShowPkmMessage(work, PartyList_Text_WokeUp);
        break;
    case PARTY_LIST_ITEM_EFFECT_CURE_POISON:
        PokemonList_ShowPkmMessage(work, PartyList_Text_CuredItsPoisoning);
        break;
    case PARTY_LIST_ITEM_EFFECT_CURE_BURN:
        PokemonList_ShowPkmMessage(work, PartyList_Text_SBurnHealed);
        break;
    case PARTY_LIST_ITEM_EFFECT_CURE_FREEZE:
        PokemonList_ShowPkmMessage(work, PartyList_Text_ThawedOut);
        break;
    case PARTY_LIST_ITEM_EFFECT_CURE_PARALYSIS:
        PokemonList_ShowPkmMessage(work, PartyList_Text_CuredParalysis);
        break;
    case PARTY_LIST_ITEM_EFFECT_CURE_ALL_STATUS:
        PokemonList_ShowPkmMessage(work, PartyList_Text_BecameHealthy);
        break;
    case PARTY_LIST_ITEM_EFFECT_RESTORE_HP:
    case PARTY_LIST_ITEM_EFFECT_REVIVE:
        work->state = PARTY_LIST_STATE_HP_CHANGE_START;
        work->previousHp = PokemonListPlate_GetHp(work, work->plates[work->cursorPos]);
        work->hpDoneFunction = PokemonList_ItemHealDone;
        break;
    case PARTY_LIST_ITEM_EFFECT_RAISE_HP_EV:
    case PARTY_LIST_ITEM_EFFECT_RAISE_ATTACK_EV:
    case PARTY_LIST_ITEM_EFFECT_RAISE_DEFENSE_EV:
    case PARTY_LIST_ITEM_EFFECT_RAISE_SPEED_EV:
    case PARTY_LIST_ITEM_EFFECT_RAISE_SPECIAL_ATTACK_EV:
    case PARTY_LIST_ITEM_EFFECT_RAISE_SPECIAL_DEFENSE_EV:
        PokemonList_ShowStatMessage(work, PartyList_Text_SBaseRose, effect - PARTY_LIST_ITEM_EFFECT_RAISE_HP_EV);
        break;
    case PARTY_LIST_ITEM_EFFECT_LOWER_HP_EV:
    case PARTY_LIST_ITEM_EFFECT_LOWER_ATTACK_EV:
    case PARTY_LIST_ITEM_EFFECT_LOWER_DEFENSE_EV:
    case PARTY_LIST_ITEM_EFFECT_LOWER_SPEED_EV:
    case PARTY_LIST_ITEM_EFFECT_LOWER_SPECIAL_ATTACK_EV:
    case PARTY_LIST_ITEM_EFFECT_LOWER_SPECIAL_DEFENSE_EV: {
        u16 stat = effect - PARTY_LIST_ITEM_EFFECT_LOWER_HP_EV;

        if (PokemonList_HasEffort(work->pkm, PKM_PARAM_EV_HP + stat, work->param->item) == FALSE) {
            PokemonList_ShowStatMessage(work, PartyList_Text_BecameMoreFriendlyIts, stat);
        } else if (PokemonParty_GetParam(work->pkm, PKM_PARAM_HAPPINESS, NULL) == 255) {
            PokemonList_ShowStatMessage(work, PartyList_Text_AdoresItsBaseFell, stat);
        } else {
            PokemonList_ShowStatMessage(work, PartyList_Text_BecameMoreFriendlyHowever, stat);
        }
        break;
    }
    case PARTY_LIST_ITEM_EFFECT_PP_UP:
    case PARTY_LIST_ITEM_EFFECT_PP_MAX:
        PokemonListMessage_CreateWordSet(work, work->message);
        PokemonListMessage_SetMoveName(work, work->message, 0, move);
        PokemonList_ShowMessage(work, PartyList_Text_SPpIncreased, TRUE, PokemonList_MessageDoneItem);
        PokemonListMessage_FreeWordSet(work, work->message);
        break;
    case PARTY_LIST_ITEM_EFFECT_RESTORE_PP:
        PokemonList_ShowPkmMessage(work, PartyList_Text_PpRestored);
        break;
    case PARTY_LIST_ITEM_EFFECT_UNUSABLE:
        break;
    }
    return effect;
}

static void PokemonList_ItemHealDone(PokemonListWork *work) {
    u16 hp = PokemonListPlate_GetHp(work, work->plates[work->cursorPos]);

    work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
    PokemonListMessage_CreateWordSet(work, work->message);
    PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
    if (work->previousHp != 0) {
        PokemonListMessage_SetNumber(work, work->message, 1, hp - work->previousHp, 3);
        PokemonList_ShowMessage(work, PartyList_Text_SHpRestoredBy, TRUE, PokemonList_MessageDoneItem);
    } else {
        PokemonList_ShowMessage(work, PartyList_Text_RecoveredFromFainting, TRUE, PokemonList_MessageDoneItem);
    }
    PokemonListMessage_FreeWordSet(work, work->message);
}

static void PokemonList_ItemReviveDone(PokemonListWork *work) {
    work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
    PokemonListMessage_CreateWordSet(work, work->message);
    PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
    if (PokemonList_FindItemTarget(work) != -1) {
        PokemonList_ShowMessage(work, PartyList_Text_RecoveredFromFainting, TRUE, PokemonList_ItemReviveNext);
    } else {
        PokemonList_ShowMessage(work, PartyList_Text_RecoveredFromFainting, TRUE, PokemonList_MessageDoneExit);
    }
    PokemonListMessage_FreeWordSet(work, work->message);
}

// Revives the next fainted Pokémon, for an item used on the whole party
static void PokemonList_ItemReviveNext(PokemonListWork *work) {
    s32 pos = PokemonList_FindItemTarget(work);

    PokemonListMessage_Close(work, work->message);
    PokemonListPlate_SetPalette(work, work->plates[work->cursorPos], PARTY_LIST_PLATE_PALETTE_NORMAL);
    work->cursorPos = pos;
    work->pkm = PokemonParty_GetPkm(work->param->party, pos);
    PokemonList_ShowItemResult(work, 0);
    StatusRecover_UseItem(work->pkm, work->param->item, 0, work->param->zoneId, work->heapId);
    PokemonListPlate_Redraw(work, work->plates[work->cursorPos]);
    GFL_SoundSEPlay(SEQ_SE_RECOVERY);
}

static void PokemonList_LevelUpMessageDone(PokemonListWork *work) {
    work->state = PARTY_LIST_STATE_LEVEL_UP;
    work->subState = PARTY_LIST_LEVELUP_DRAW_GAINS;
    work->param->learnIndex = 0;
    PokemonListMessage_DrawKeyCursor(work, work->message);
}

// Called once the message of a move learned is read: on to the next move
void PokemonList_LearnMessageDone(PokemonListWork *work) {
    work->state = PARTY_LIST_STATE_LEVEL_UP;
    work->subState = PARTY_LIST_LEVELUP_LEARN_MOVES;
}

// The level up: shows the stats' gains, then the stats, then teaches the moves learned at the level, and checks for
// an evolution
void PokemonList_UpdateLevelUp(PokemonListWork *work) {
    switch (work->subState) {
    case PARTY_LIST_LEVELUP_DRAW_GAINS: {
        BOOL bigGain = FALSE;
        u8 i;
        u8 row;

        work->statsWindow = BmpWindow_CreateDynamic(0, 1, 1, 14, 12, 14, TRUE);
        BmpWindow_DrawFrame(work->statsWindow, WINDOW_FRAME_TRANSFER_VBLANK, 1, 12);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->statsWindow), 15);
        BmpWindow_Transfer(work->statsWindow);
        for (i = 0; i < STAT_COUNT; i++) {
            u32 gain = PokemonParty_GetParam(work->pkm, sStatParams[i], NULL) - work->previousStats[i];
            StringBuf *name;
            StringBuf *format;
            StringBuf *str;
            WordSet *wordSet;
            u16 width;

            if (gain >= 10) {
                bigGain = TRUE;
            }
            name = GFL_MessageDataLoadStringBufferNew(work->messageData, PartyList_Text_MaxHp + i);
            PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->statsWindow), 0, i * 16, name, work->font,
                                  0x440);
            GFL_StringBufFree(name);
            format = GFL_MessageDataLoadStringBufferNew(work->messageData, PartyList_Text_Empty_52);
            str = GFL_StringBufCreate(32, work->heapId);
            wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
            WordSetNumber(wordSet, 0, gain, 3, 0, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, format);
            width = GFL_FontGetBlockWidth(str, work->font, 0);
            PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->statsWindow), 104 - width, i * 16, str,
                                  work->font, 0x440);
            GFL_StringBufFree(format);
            GFL_StringBufFree(str);
            GFL_WordSetSystemFree(wordSet);
        }
        for (row = 0; row < 6; row++) {
            u8 x = bigGain == TRUE ? 72 : 80;
            StringBuf *plus = GFL_MessageDataLoadStringBufferNew(work->messageData, PartyList_Text_Empty_51);

            PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->statsWindow), x, row * 16, plus,
                                  work->font, 0x440);
            GFL_StringBufFree(plus);
        }
        work->subState = PARTY_LIST_LEVELUP_TRANSFER_GAINS;
        break;
    }
    case PARTY_LIST_LEVELUP_TRANSFER_GAINS:
        if (PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(work->statsWindow)) == FALSE) {
            BmpWindow_Transfer(work->statsWindow);
            work->subState = PARTY_LIST_LEVELUP_WAIT_GAINS;
        }
        break;
    case PARTY_LIST_LEVELUP_WAIT_GAINS:
        if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) ||
            GFL_HIDIsTouchPressed() == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            work->subState = PARTY_LIST_LEVELUP_DRAW_STATS;
        }
        break;
    case PARTY_LIST_LEVELUP_DRAW_STATS: {
        u8 i;

        GFL_BitmapFillArea(BmpWindow_GetBitmap(work->statsWindow), 80, 0, 32, 96, 15);
        for (i = 0; i < STAT_COUNT; i++) {
            u32 stat = PokemonParty_GetParam(work->pkm, sStatParams[i], NULL);
            StringBuf *format = GFL_MessageDataLoadStringBufferNew(work->messageData, PartyList_Text_Empty_52);
            StringBuf *str = GFL_StringBufCreate(32, work->heapId);
            WordSet *wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
            u16 width;

            WordSetNumber(wordSet, 0, stat, 3, 0, TRUE);
            GFL_WordSetFormatStringBuffer(wordSet, str, format);
            width = GFL_FontGetBlockWidth(str, work->font, 0);
            PrintQueue_PrintColor(work->printQueue, BmpWindow_GetBitmap(work->statsWindow), 104 - width, i * 16, str,
                                  work->font, 0x440);
            GFL_StringBufFree(format);
            GFL_StringBufFree(str);
            GFL_WordSetSystemFree(wordSet);
        }
        work->subState = PARTY_LIST_LEVELUP_TRANSFER_STATS;
        break;
    }
    case PARTY_LIST_LEVELUP_TRANSFER_STATS:
        if (PrintQueue_IsBitmapPending(work->printQueue, BmpWindow_GetBitmap(work->statsWindow)) == FALSE) {
            BmpWindow_Transfer(work->statsWindow);
            work->subState = PARTY_LIST_LEVELUP_WAIT_STATS;
        }
        break;
    case PARTY_LIST_LEVELUP_WAIT_STATS:
        if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) ||
            GFL_HIDIsTouchPressed() == TRUE) {
            work->subState = PARTY_LIST_LEVELUP_LEARN_MOVES;
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            BmpWindow_ClearScreen(work->statsWindow);
            BmpWindow_ClearFrame(work->statsWindow, WINDOW_FRAME_TRANSFER_VBLANK);
            BmpWindow_Free(work->statsWindow);
            work->statsWindow = NULL;
        }
        break;
    case PARTY_LIST_LEVELUP_LEARN_MOVES: {
        u16 move = PokemonParty_LearnNextLevelMove(work->pkm, &work->param->learnIndex, work->heapId);

        PokemonListMessage_Close(work, work->message);
        if (move == 0) {
            work->subState = PARTY_LIST_LEVELUP_CHECK_EVOLUTION;
        } else if (move == LEARN_MOVE_KNOWN) {
            work->subState = PARTY_LIST_LEVELUP_CHECK_EVOLUTION;
        } else if (move & LEARN_MOVE_NO_SLOT) {
            work->param->move = move - LEARN_MOVE_NO_SLOT;
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_SetMoveName(work, work->message, 1, work->param->move);
            PokemonList_ShowMessage(work, PartyList_Text_WantsLearnMoveHowever, FALSE, PokemonList_AskReplaceMove);
            PokemonListMessage_FreeWordSet(work, work->message);
        } else {
            PokemonListMessage_CreateWordSet(work, work->message);
            PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
            PokemonListMessage_SetMoveName(work, work->message, 1, move);
            PokemonList_ShowMessage(work, PartyList_Text_Learned, TRUE, PokemonList_LearnMessageDone);
            PokemonListMessage_FreeWordSet(work, work->message);
        }
        break;
    }
    case PARTY_LIST_LEVELUP_CHECK_EVOLUTION: {
        // Read but not used
        u32 species = PokemonParty_GetParam(work->pkm, PKM_PARAM_SPECIES, NULL);

        if (CheckEvolveSpecies(work->param->party, work->pkm, EVO_CHECK_LEVEL_UP, work->param->zoneId,
                               work->param->season, NULL, work->heapId) != 0) {
            work->state = PARTY_LIST_STATE_EXIT_WAIT_BUTTON;
            work->param->index = work->cursorPos;
            work->param->result = PARTY_LIST_RESULT_EVOLVE_LEVEL;
        } else {
            work->param->mode = PARTY_LIST_MODE_USE_ITEM;
            work->param->index = work->cursorPos;
            work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
            PokemonList_MessageDoneItem(work);
        }
        break;
    }
    }
}

static BOOL PokemonList_HasEffort(PartyPkm *pkm, u32 param, u16 item) {
    BOOL result = FALSE;

    if (PokemonParty_GetParam(pkm, param, NULL) != 0) {
        result = TRUE;
    }
    return result;
}

static void PokemonList_ShowPkmMessage(PokemonListWork *work, u32 messageId) {
    work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
    PokemonListMessage_CreateWordSet(work, work->message);
    PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
    PokemonList_ShowMessage(work, messageId, TRUE, PokemonList_MessageDoneItem);
    PokemonListMessage_FreeWordSet(work, work->message);
}

static void PokemonList_ShowStatMessage(PokemonListWork *work, u32 messageId, u16 stat) {
    work->param->result = PARTY_LIST_RESULT_ITEM_DONE;
    PokemonListMessage_CreateWordSet(work, work->message);
    PokemonListMessage_SetPkmName(work, work->message, 0, work->pkm);
    PokemonListMessage_SetStatName(work, work->message, 1, stat);
    PokemonList_ShowMessage(work, messageId, TRUE, PokemonList_MessageDoneItem);
    PokemonListMessage_FreeWordSet(work, work->message);
}
