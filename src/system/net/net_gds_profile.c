// The ROM names this file gds_profile.c.
#include "types.h"
#include "constants/language.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "constants/version.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/os.h"
#include "pml/pml_country_region.h"
#include "pml/pml_pokemon_party.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_word.h"
#include "system/game/game_data.h"
#include "system/net/net_gds_profile.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_trainer_game_info.h"
#include "system/save_data/save_data_unity_tower.h"
#include "system/system_easy_chat.h"
#include "system/ui/ui_string_tool.h"
#include <stddef.h>

// The profile of the player that a battle video or a musical photo sent to the Global Link carries

// The species and the forms' entries that a profile's Pokémon can be
#define GDS_PROFILE_SPECIES_END 686
#define GDS_PROFILE_UNION_VIEW_MAX 15
// The sentences an introduction can be: the first five types and their first twenty sentences
#define GDS_PROFILE_EASY_CHAT_TYPE_END 5
#define GDS_PROFILE_EASY_CHAT_ID_MAX 19
// The introduction that replaces a broken one
#define GDS_PROFILE_DEFAULT_EASY_CHAT_TYPE 4
#define GDS_PROFILE_DEFAULT_EASY_CHAT_WORD 29

static u8 getValidLanguage(GdsProfile *profile);

GdsProfile *GdsProfile_Create(u32 heapId) {
    GdsProfile *profile = GFL_HeapAllocate(heapId, sizeof(GdsProfile), FALSE, "gds_profile.c", 80);

    MI_CpuFill8(profile, 0, sizeof(GdsProfile));
    return profile;
}

void GdsProfile_Free(GdsProfile *profile) {
    GFL_HeapFree(profile);
}

void GdsProfile_SetFromGameData(GdsProfile *profile, GameData *gameData) {
    SaveControl *save = GameData_GetSaveControl(gameData);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);
    UnityTowerSurveySave *survey = getUnityTower_SurveySaveBlkAddrress(save);
    TrainerGameInfoSave *gameInfo = getTrainerCardDataBlkAddress(gameData);
    CGearSave *cgear = CGearPhrases_GetBlock(save);
    OSOwnerInfo ownerInfo;
    int species;
    int form;
    int egg;
    int gender;
    int i;

    OS_GetOwnerInfo(&ownerInfo);
    GetFavePokemonData(gameInfo, &species, &form, &egg, &gender);
    MI_CpuFill8(profile, 0, sizeof(GdsProfile));
    wcharsncpy(GetPlayerName(playerInfo), profile->name, GDS_PROFILE_NAME_LENGTH);
    profile->trainerId = getIDAsUInt(playerInfo);
    profile->sex = getTrainerGender(playerInfo);
    profile->species = species;
    profile->form = form;
    profile->egg = egg;
    profile->gender = gender;
    profile->country = UnityTowerVisitor_GetCountry(playerInfo);
    profile->region = UnityTowerVisitor_GetProvince(playerInfo);
    for (i = 0; i < GDS_PROFILE_INTRODUCTION_LENGTH; i++) {
        profile->introduction.text[i] = GFL_StringBufGetTerminator();
    }
    CGearPhrases_Get(cgear, 0, &profile->introduction.easyChat);
    profile->birthMonth = ownerInfo.birthday.month;
    profile->unionView = PlayerInfo_GetUnionView(playerInfo);
    profile->version = GAME_VERSION;
    profile->language = GAME_LANGUAGE;
    profile->crc = getCRC16(profile, offsetof(GdsProfile, crc));
}

StringBuf *GdsProfile_CreateNameStringBuf(GdsProfile *profile, u32 heapId) {
    StringBuf *name = GFL_StringBufCreate(15, heapId);

    GFL_StringBufLoadFixedString(name, profile->name, 15);
    return name;
}

u32 GdsProfile_GetSex(GdsProfile *profile) {
    if (profile->sex != GENDER_MALE && profile->sex != GENDER_FEMALE) {
        return GENDER_MALE;
    }
    return profile->sex;
}

u32 GdsProfile_GetSpecies(GdsProfile *profile) {
    if (profile->species >= GDS_PROFILE_SPECIES_END) {
        return 0;
    }
    return profile->species;
}

u32 GdsProfile_GetForm(GdsProfile *profile) {
    if (profile->species >= GDS_PROFILE_SPECIES_END) {
        return 0;
    }
    return PML_PkmGetSpriteForme(profile->species, profile->form);
}

u32 GdsProfile_GetGender(GdsProfile *profile) {
    if (profile->gender != 0 && profile->gender != 1) {
        return 0;
    }
    return profile->gender;
}

BOOL GdsProfile_IsEgg(GdsProfile *profile) {
    if (profile->egg > TRUE) {
        return TRUE;
    }
    return profile->egg;
}

u32 GdsProfile_GetCountry(GdsProfile *profile) {
    return Country_GetValidCountry(profile->country, profile->region, getValidLanguage(profile));
}

u32 GdsProfile_GetRegion(GdsProfile *profile) {
    return Country_GetValidRegion(profile->country, profile->region, getValidLanguage(profile));
}

StringBuf *GdsProfile_GetIntroduction(GdsProfile *profile, EasyChatData *easyChat, u32 heapId) {
    int errors = 0;

    if (!profile->introductionIsText) {
        u32 category;
        u32 index;

        *easyChat = profile->introduction.easyChat;
        if (easyChat->type >= GDS_PROFILE_EASY_CHAT_TYPE_END) {
            errors++;
        } else if (easyChat->id > GDS_PROFILE_EASY_CHAT_ID_MAX) {
            errors++;
        } else if ((easyChat->words[0] != EASY_CHAT_WORD_NULL &&
                    !EasyChatWord_GetMessage(easyChat->words[0], &category, &index)) ||
                   (easyChat->words[1] != EASY_CHAT_WORD_NULL &&
                    !EasyChatWord_GetMessage(easyChat->words[1], &category, &index))) {
            errors++;
        }
        if (errors > 0) {
            EasyChatData_Init(easyChat, GDS_PROFILE_DEFAULT_EASY_CHAT_TYPE);
            easyChat->id = 0;
            easyChat->words[0] =
                EasyChatWord_FromMessage(TEXT_BANK_PMS_WORDS_TRAINER, GDS_PROFILE_DEFAULT_EASY_CHAT_WORD);
            easyChat->words[1] = EASY_CHAT_WORD_NULL;
        }
        return NULL;
    } else {
        StringBuf *text = GFL_StringBufCreate(GDS_PROFILE_INTRODUCTION_LENGTH, heapId);

        GFL_StringBufLoadFixedString(text, profile->introduction.text, GDS_PROFILE_INTRODUCTION_LENGTH);
        return text;
    }
}

u32 GdsProfile_GetBirthMonth(GdsProfile *profile) {
    if (profile->birthMonth < 1 || profile->birthMonth > 12) {
        return 1;
    }
    return profile->birthMonth;
}

u32 GdsProfile_GetUnionView(GdsProfile *profile) {
    if (profile->unionView > GDS_PROFILE_UNION_VIEW_MAX) {
        return 0;
    }
    return profile->unionView;
}

// The language of the game that made the profile, or English if it isn't one
static u8 getValidLanguage(GdsProfile *profile) {
    switch (profile->language) {
    case LANGUAGE_JAPANESE:
    case LANGUAGE_ENGLISH:
    case LANGUAGE_FRENCH:
    case LANGUAGE_ITALIAN:
    case LANGUAGE_GERMAN:
    case LANGUAGE_SPANISH:
    case LANGUAGE_KOREAN:
        return profile->language;
    }
    return LANGUAGE_ENGLISH;
}
