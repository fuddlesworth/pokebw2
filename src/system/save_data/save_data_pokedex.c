#include "types.h"
#include "constants/language.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "constants/species.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"

// The Pokédex's save block: the species caught, the ones seen by sex, shininess and form, which of them the Pokédex
// shows, and the languages of the entries. The ROM has no string for the file, so the name is a guess. The names
// are swan's where there is one. Block 0x36.

#define NATIONAL_DEX_COMPLETE 636
#define UNOVA_DEX_COMPLETE 297
// A species that isn't in the regional Pokédex, in its table
#define REGIONAL_DEX_NONE 999

// A species with forms and the count of them
typedef struct {
    u16 species;
    u16 count;
} PokemonDexFormEntry;

// The professor's evaluation for up to max Pokémon. The list ends with a max of 0, for any count
typedef struct {
    u16 max;
    u16 value;
} PokemonDexEvaluation;

static BOOL PML_PkmIsBadMonsNumber(u16 species);
static void PokemonDex_SetLanguageSeen(PokemonDexSave *pokedex, u32 species, u32 language);
static BOOL PML_PkmIsNationalDexExclude(u16 species);
static BOOL PML_PkmIsRegionalDexExclude(u16 species);
static int getIndexPokemonWithForms(u16 species);
static int getIndexNumberOfPkmForm(u16 species);
static void PokemonDex_SetSeenSex(PokemonDexSave *pokedex, u32 species, u32 sex, BOOL rare);
static void getForm(PokemonDexSave *pokedex, u32 species, u32 sex, BOOL rare, u32 form);
static u16 PokemonDex_GetCaughtNumber(PokemonDexSave *pokedex, HeapID heapId);
static u16 PokemonDex_GetCaughtNoPermissive(PokemonDexSave *pokedex);
static u16 PokemonDex_GetCaughtNoUnovaPermissive(PokemonDexSave *pokedex, HeapID heapId);
static u16 PokemonDex_GetSeenNoUnovaPermissive(PokemonDexSave *pokedex, HeapID heapId);
static u16 PokemonDex_LookupEvaluation(const PokemonDexEvaluation *table, int count);

static const u16 UNOVA_DEX_COMPLETION_EXCLUSIONS[] = {
    SPECIES_KELDEO,
    SPECIES_MELOETTA,
    SPECIES_GENESECT,
    SPECIES_VICTINI,
};

// clang-format off
static const u16 NATIONAL_DEX_COMPLETION_EXCLUSIONS[] = {
    SPECIES_MEW,     SPECIES_CELEBI,  SPECIES_JIRACHI, SPECIES_DEOXYS,   SPECIES_PHIONE,
    SPECIES_MANAPHY, SPECIES_DARKRAI, SPECIES_SHAYMIN, SPECIES_ARCEUS,   SPECIES_KELDEO,
    SPECIES_MELOETTA, SPECIES_GENESECT, SPECIES_VICTINI,
};

// clang-format on

// clang-format off
static const PokemonDexFormEntry pokemonFormList[] = {
    { SPECIES_UNOWN, 28 },     { SPECIES_DEOXYS, 4 },   { SPECIES_SHAYMIN, 2 },  { SPECIES_GIRATINA, 2 },
    { SPECIES_ROTOM, 6 },      { SPECIES_SHELLOS, 2 },  { SPECIES_GASTRODON, 2 }, { SPECIES_BURMY, 3 },
    { SPECIES_WORMADAM, 3 },   { SPECIES_CASTFORM, 4 }, { SPECIES_CHERRIM, 2 },  { SPECIES_DEERLING, 4 },
    { SPECIES_SAWSBUCK, 4 },   { SPECIES_MELOETTA, 2 }, { SPECIES_DARMANITAN, 2 }, { SPECIES_BASCULIN, 2 },
    { SPECIES_KYUREM, 3 },     { SPECIES_KELDEO, 2 },   { SPECIES_THUNDURUS, 2 }, { SPECIES_TORNADUS, 2 },
    { SPECIES_LANDORUS, 2 },   { 0, 0 },
};

// clang-format on

static inline void SetBit(u8 *bits, u16 index) {
    bits[index >> 3] |= (u8)(1 << (index & 7));
}

static inline void ClearBit(u8 *bits, u16 index) {
    bits[index >> 3] &= (u8)((1 << (index & 7)) ^ 0xff);
}

static inline BOOL CheckBit(const u8 *bits, u16 index) {
    if (bits[index >> 3] & (1 << (index & 7))) {
        return TRUE;
    }
    return FALSE;
}

// The same by species
static inline void SetSpeciesBit(u8 *bits, u16 species) {
    u16 bit = species - 1;

    bits[bit >> 3] |= (u8)(1 << (bit & 7));
}

static inline void ClearSpeciesBit(u8 *bits, u16 species) {
    species--;
    bits[species >> 3] &= (u8)((1 << (species & 7)) ^ 0xff);
}

static inline BOOL CheckSpeciesBit(const u8 *bits, u16 species) {
    u16 bit = species - 1;

    if (bits[bit >> 3] & (1 << (bit & 7))) {
        return TRUE;
    }
    return FALSE;
}

// The list of the species seen of a kind
static inline const u8 *SeenList(const PokemonDexSave *pokedex, u16 kind) {
    return pokedex->seen + kind * POKEDEX_SPECIES_BYTES;
}

static inline void SetSeen(PokemonDexSave *pokedex, u16 kind, u16 species) {
    SetSpeciesBit(pokedex->seen + kind * POKEDEX_SPECIES_BYTES, species);
}

static inline BOOL CheckSeen(const PokemonDexSave *pokedex, u16 kind, u16 species) {
    return CheckSpeciesBit(SeenList(pokedex, kind), species);
}

static inline BOOL CheckShown(const PokemonDexSave *pokedex, u16 kind, u16 species) {
    return CheckSpeciesBit(pokedex->shown + kind * POKEDEX_SPECIES_BYTES, species);
}

static BOOL PML_PkmIsBadMonsNumber(u16 species) {
    if (species == 0 || species > SPECIES_GENESECT) {
        return TRUE;
    }
    return FALSE;
}

// Adds a language to the ones a species was caught in
static void PokemonDex_SetLanguageSeen(PokemonDexSave *pokedex, u32 species, u32 language) {
    if (language > LANGUAGE_KOREAN || language == 6 || language == 0) {
        return;
    }
    if (species > POKEDEX_LANGUAGE_SPECIES_MAX) {
        return;
    }
    if (language >= LANGUAGE_SPANISH) {
        language--;
    }
    SetBit(pokedex->languages, (species - 1) * POKEDEX_LANGUAGE_COUNT + (language - 1));
}

// Whether a species counts for the national Pokédex's completion, and for the regional one's
static BOOL PML_PkmIsNationalDexExclude(u16 species) {
    u32 i;

    for (i = 0; i < NELEMS(NATIONAL_DEX_COMPLETION_EXCLUSIONS); i++) {
        if (species == NATIONAL_DEX_COMPLETION_EXCLUSIONS[i]) {
            return FALSE;
        }
    }
    return TRUE;
}

static BOOL PML_PkmIsRegionalDexExclude(u16 species) {
    u32 i;

    for (i = 0; i < NELEMS(UNOVA_DEX_COMPLETION_EXCLUSIONS); i++) {
        if (species == UNOVA_DEX_COMPLETION_EXCLUSIONS[i]) {
            return FALSE;
        }
    }
    return TRUE;
}

// The bit of a species' first form in the lists of forms, or -1 for a species without forms
static int getIndexPokemonWithForms(u16 species) {
    int index = 0;
    int i = 0;

    do {
        if (species == pokemonFormList[i].species) {
            return index;
        }
        index += pokemonFormList[i].count;
        i++;
    } while (pokemonFormList[i].species != 0);
    return -1;
}

// The species' entry in pokemonFormList, or -1
static int getIndexNumberOfPkmForm(u16 species) {
    int i = 0;

    do {
        if (species == pokemonFormList[i].species) {
            return i;
        }
        i++;
    } while (pokemonFormList[i].species != 0);
    return -1;
}

// Sets a species as seen in a sex and shininess
static void PokemonDex_SetSeenSex(PokemonDexSave *pokedex, u32 species, u32 sex, BOOL rare) {
    if (sex == GENDER_MALE) {
        if (rare == TRUE) {
            SetSeen(pokedex, POKEDEX_KIND_RARE_MALE, species);
        } else {
            SetSeen(pokedex, POKEDEX_KIND_MALE, species);
        }
    } else if (sex == GENDER_FEMALE) {
        if (rare == TRUE) {
            SetSeen(pokedex, POKEDEX_KIND_RARE_FEMALE, species);
        } else {
            SetSeen(pokedex, POKEDEX_KIND_FEMALE, species);
        }
    } else {
        if (rare == TRUE) {
            SetSeen(pokedex, POKEDEX_KIND_RARE_MALE, species);
        } else {
            SetSeen(pokedex, POKEDEX_KIND_MALE, species);
        }
    }
}

// Sets a form of a species as seen, and all the forms of the species that change form in battle
static void getForm(PokemonDexSave *pokedex, u32 species, u32 sex, BOOL rare, u32 form) {
    int index = getIndexPokemonWithForms(species);
    u32 count;
    u16 i;

    if (index == -1) {
        return;
    }
    if (species == SPECIES_CASTFORM) {
        form = 0;
        count = 4;
    } else if (species == SPECIES_CHERRIM) {
        form = 0;
        count = 2;
    } else if (species == SPECIES_DARMANITAN) {
        form = 0;
        count = 2;
    } else if (species == SPECIES_MELOETTA) {
        form = 0;
        count = 2;
    } else {
        if (form >= getNumberOfForms(species)) {
            form = 0;
        }
        count = 1;
    }
    if (rare == TRUE) {
        for (i = 0; i < count; i++) {
            SetBit(pokedex->seenForms + POKEDEX_FORM_BYTES, i + (index + form));
        }
    } else {
        for (i = 0; i < count; i++) {
            SetBit(pokedex->seenForms, i + (index + form));
        }
    }
}

u32 getSizeofPokedexData(void) {
    return sizeof(PokemonDexSave);
}

void initPokedex(PokemonDexSave *pokedex) {
    MI_CpuFill8(pokedex, 0, sizeof(PokemonDexSave));
    pokedex->magic = POKEDEX_MAGIC;
    givePlayerPokedex(pokedex);
}

PokemonDexSave *getPokedexSaveAddress(SaveControl *save) {
    return SaveControl_GetBlockPtr(save, SAVE_BLOCK_POKEDEX);
}

PokemonDexSave *GameData_GetPokedex(GameData *gameData) {
    return getPokedexSaveAddress(GameData_GetSaveControl(gameData));
}

void PokemonDex_SetNationalObtained(PokemonDexSave *pokedex) {
    pokedex->nationalObtained = TRUE;
}

BOOL PokemonDex_IsNationalObtained(PokemonDexSave *pokedex) {
    return pokedex->nationalObtained;
}

void PokemonDex_EnableHabitatList(PokemonDexSave *pokedex) {
    pokedex->habitatListEnabled = TRUE;
}

BOOL PokemonDex_IsHabitatListEnabled(PokemonDexSave *pokedex) {
    return pokedex->habitatListEnabled;
}

void givePlayerPokedex(PokemonDexSave *pokedex) {
    pokedex->given = 1;
}

u32 PokemonDex_IsGiven(PokemonDexSave *pokedex) {
    return pokedex->given;
}

void PokemonDex_SetMode(PokemonDexSave *pokedex, u32 mode) {
    pokedex->mode = mode;
}

u32 PokemonDex_GetMode(PokemonDexSave *pokedex) {
    return pokedex->mode;
}

void PokemonDex_SetLastSpecies(PokemonDexSave *pokedex, u16 species) {
    pokedex->lastSpecies = species;
}

u16 PokemonDex_GetLastSpecies(PokemonDexSave *pokedex) {
    return pokedex->lastSpecies;
}

// Each shown list is passed through a cast to its own type, as BW1's version (another decomp) passes it
void addToDex(PokemonDexSave *pokedex, u16 species, u32 sex, BOOL rare, u32 form) {
    u32 i;
    u32 j;
    u32 index;

    index = 0;
    i = 0;
    do {
        if (species == pokemonFormList[i].species) {
            for (j = 0; j < pokemonFormList[i].count; j++) {
                ClearBit((u8 *)pokedex->shownForms, index + j);
                ClearBit((u8 *)(pokedex->shownForms + POKEDEX_FORM_BYTES), index + j);
            }
            if (form >= pokemonFormList[i].count) {
                form = 0;
            }
            if (rare == TRUE) {
                SetBit((u8 *)(pokedex->shownForms + POKEDEX_FORM_BYTES), index + form);
            } else {
                SetBit((u8 *)pokedex->shownForms, index + form);
            }
            break;
        }
        index += pokemonFormList[i].count;
        i++;
    } while (pokemonFormList[i].species != 0);

    for (i = 0; i < POKEDEX_KIND_COUNT; i++) {
        ClearSpeciesBit((u8 *)(pokedex->shown + i * POKEDEX_SPECIES_BYTES), species);
    }
    if (sex == GENDER_MALE) {
        if (rare == TRUE) {
            SetSpeciesBit((u8 *)(pokedex->shown + POKEDEX_KIND_RARE_MALE * POKEDEX_SPECIES_BYTES), species);
        } else {
            SetSpeciesBit((u8 *)(pokedex->shown + POKEDEX_KIND_MALE * POKEDEX_SPECIES_BYTES), species);
        }
    } else if (sex == GENDER_FEMALE) {
        if (rare == TRUE) {
            SetSpeciesBit((u8 *)(pokedex->shown + POKEDEX_KIND_RARE_FEMALE * POKEDEX_SPECIES_BYTES), species);
        } else {
            SetSpeciesBit((u8 *)(pokedex->shown + POKEDEX_KIND_FEMALE * POKEDEX_SPECIES_BYTES), species);
        }
    } else {
        if (rare == TRUE) {
            SetSpeciesBit((u8 *)(pokedex->shown + POKEDEX_KIND_RARE_MALE * POKEDEX_SPECIES_BYTES), species);
        } else {
            SetSpeciesBit((u8 *)(pokedex->shown + POKEDEX_KIND_MALE * POKEDEX_SPECIES_BYTES), species);
        }
    }
}

u16 getNumberOfForms(u16 species) {
    int entry = getIndexNumberOfPkmForm(species);

    if (entry != -1) {
        return pokemonFormList[entry].count;
    }
    return 1;
}

void PokemonDex_GetShownSexRareForm(PokemonDexSave *pokedex, u16 species, u32 *sex, u32 *rare, u32 *form,
                                    HeapID heapId) {
    int entry = getIndexNumberOfPkmForm(species);
    PersonalData *personal;

    if (entry != -1) {
        int index = getIndexPokemonWithForms(species);
        u32 i;

        for (i = 0; i < pokemonFormList[entry].count; i++) {
            if (CheckBit(pokedex->shownForms, index + i)) {
                *form = i;
                *rare = FALSE;
                break;
            }
            if (CheckBit(pokedex->shownForms + POKEDEX_FORM_BYTES, index + i)) {
                *form = i;
                *rare = TRUE;
                break;
            }
        }
        if (CheckShown(pokedex, POKEDEX_KIND_MALE, species) || CheckShown(pokedex, POKEDEX_KIND_RARE_MALE, species)) {
            *sex = GENDER_MALE;
        }
        if (CheckShown(pokedex, POKEDEX_KIND_FEMALE, species) ||
            CheckShown(pokedex, POKEDEX_KIND_RARE_FEMALE, species)) {
            *sex = GENDER_FEMALE;
        }
    } else {
        *form = 0;
        if (CheckShown(pokedex, POKEDEX_KIND_MALE, species)) {
            *sex = GENDER_MALE;
            *rare = FALSE;
        }
        if (CheckShown(pokedex, POKEDEX_KIND_FEMALE, species)) {
            *sex = GENDER_FEMALE;
            *rare = FALSE;
        }
        if (CheckShown(pokedex, POKEDEX_KIND_RARE_MALE, species)) {
            *sex = GENDER_MALE;
            *rare = TRUE;
        }
        if (CheckShown(pokedex, POKEDEX_KIND_RARE_FEMALE, species)) {
            *sex = GENDER_FEMALE;
            *rare = TRUE;
        }
    }
    personal = PML_PersonalLoad(species, *form, heapId);
    if (PML_PersonalGetParam(personal, PERSONAL_SEX_RATIO) == GENDER_RATIO_GENDERLESS) {
        *sex = GENDER_UNKNOWN;
    }
    PML_PersonalFree(personal);
}

void addPkmToDex(PokemonDexSave *pokedex, PartyPkm *pkm) {
    BOOL wasEncrypted = PokemonParty_DecryptPkm(pkm);
    BOOL rare;
    u32 personality;
    u32 language;
    u32 sex;
    u32 form;
    u16 species;

    if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == TRUE) {
        PokemonParty_EncryptPkm(pkm, wasEncrypted);
        return;
    }
    species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    personality = PokemonParty_GetParam(pkm, PKM_PARAM_PID, NULL);
    form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    language = PokemonParty_GetParam(pkm, PKM_PARAM_REGION, NULL);
    sex = PokemonParty_GetSex(pkm);
    rare = PokemonParty_IsRare(pkm);
    PokemonParty_EncryptPkm(pkm, wasEncrypted);
    if (PML_PkmIsBadMonsNumber(species)) {
        return;
    }
    if (!PokemonDex_IsSeen(pokedex, species)) {
        addToDex(pokedex, species, sex, rare, form);
    }
    if (species == SPECIES_SPINDA && pokedex->spindaPersonality == 0) {
        pokedex->spindaPersonality = personality;
    }
    PokemonDex_SetSeenSex(pokedex, species, sex, rare);
    getForm(pokedex, species, sex, rare, form);
    PokemonDex_SetLanguageSeen(pokedex, species, language);
    SetSpeciesBit(pokedex->caught, species);
}

BOOL PokemonDex_IsCaught(PokemonDexSave *pokedex, u16 species) {
    if (PML_PkmIsBadMonsNumber(species)) {
        return FALSE;
    }
    return CheckSpeciesBit(pokedex->caught, species);
}

static u16 PokemonDex_GetCaughtNumber(PokemonDexSave *pokedex, HeapID heapId) {
    if (PokemonDex_IsNationalObtained(pokedex)) {
        return PokemonDex_GetCaughtNoNational(pokedex);
    }
    return PokemonDex_GetCaughtNoUnova(pokedex, heapId);
}

u16 PokemonDex_GetCaughtNoNational(PokemonDexSave *pokedex) {
    int count = 0;
    int i;

    for (i = 1; i <= SPECIES_GENESECT; i++) {
        if (PokemonDex_IsCaught(pokedex, i) == TRUE) {
            count++;
        }
    }
    return count;
}

u16 PokemonDex_GetCaughtNoUnova(PokemonDexSave *pokedex, HeapID heapId) {
    u16 i;
    u16 count = 0;
    u16 *table = PML_PersonalLoadRegionalDexTable(heapId, NULL);

    for (i = 1; i <= SPECIES_GENESECT; i++) {
        if (PokemonDex_IsCaught(pokedex, i) == TRUE && table[i] != REGIONAL_DEX_NONE) {
            count++;
        }
    }
    GFL_HeapFree(table);
    return count;
}

void PokemonDex_RegistPkm(PokemonDexSave *pokedex, PartyPkm *pkm) {
    BOOL wasEncrypted = PokemonParty_DecryptPkm(pkm);
    BOOL rare;
    u32 personality;
    u32 sex;
    u32 form;
    u16 species;

    if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == TRUE) {
        PokemonParty_EncryptPkm(pkm, wasEncrypted);
        return;
    }
    species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    personality = PokemonParty_GetParam(pkm, PKM_PARAM_PID, NULL);
    form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    sex = PokemonParty_GetSex(pkm);
    rare = PokemonParty_IsRare(pkm);
    PokemonParty_EncryptPkm(pkm, wasEncrypted);
    if (PML_PkmIsBadMonsNumber(species)) {
        return;
    }
    if (!PokemonDex_IsSeen(pokedex, species)) {
        addToDex(pokedex, species, sex, rare, form);
    }
    if (species == SPECIES_SPINDA && pokedex->spindaPersonality == 0) {
        pokedex->spindaPersonality = personality;
    }
    PokemonDex_SetSeenSex(pokedex, species, sex, rare);
    getForm(pokedex, species, sex, rare, form);
}

BOOL PokemonDex_IsSeen(PokemonDexSave *pokedex, u16 species) {
    u32 i;

    if (PML_PkmIsBadMonsNumber(species)) {
        return FALSE;
    }
    for (i = 0; i < POKEDEX_KIND_COUNT; i++) {
        if (CheckSeen(pokedex, i, species)) {
            return TRUE;
        }
    }
    return FALSE;
}

u32 countSeenDexPokes(PokemonDexSave *pokedex, HeapID heapId) {
    if (PokemonDex_IsNationalObtained(pokedex)) {
        return PokemonDex_GetSeenNoNational(pokedex);
    }
    return PokemonDex_GetSeenNoUnova(pokedex, heapId);
}

u16 PokemonDex_GetSeenNoNational(PokemonDexSave *pokedex) {
    int count = 0;
    int i;

    for (i = 1; i <= SPECIES_GENESECT; i++) {
        if (PokemonDex_IsSeen(pokedex, i) == TRUE) {
            count++;
        }
    }
    return count;
}

u16 PokemonDex_GetSeenNoUnova(PokemonDexSave *pokedex, HeapID heapId) {
    u16 i;
    u16 count = 0;
    u16 *table = PML_PersonalLoadRegionalDexTable(heapId, NULL);

    for (i = 1; i <= SPECIES_GENESECT; i++) {
        if (PokemonDex_IsSeen(pokedex, i) == TRUE && table[i] != REGIONAL_DEX_NONE) {
            count++;
        }
    }
    GFL_HeapFree(table);
    return count;
}

BOOL PokemonDex_HasSeenVariant(PokemonDexSave *pokedex, u16 species, u32 sex, BOOL rare, u32 form) {
    int index;

    if (PML_PkmIsBadMonsNumber(species)) {
        return -1;
    }
    index = getIndexPokemonWithForms(species);
    if (index != -1) {
        return CheckBit(pokedex->seenForms + rare * POKEDEX_FORM_BYTES, index + form);
    }
    if (sex == GENDER_MALE) {
        if (rare == TRUE) {
            return CheckSeen(pokedex, POKEDEX_KIND_RARE_MALE, species);
        } else {
            return CheckSeen(pokedex, POKEDEX_KIND_MALE, species);
        }
    } else if (sex == GENDER_FEMALE) {
        if (rare == TRUE) {
            return CheckSeen(pokedex, POKEDEX_KIND_RARE_FEMALE, species);
        } else {
            return CheckSeen(pokedex, POKEDEX_KIND_FEMALE, species);
        }
    } else {
        if (rare == TRUE) {
            if (CheckSeen(pokedex, POKEDEX_KIND_RARE_MALE, species) ||
                CheckSeen(pokedex, POKEDEX_KIND_RARE_FEMALE, species)) {
                return TRUE;
            }
        } else {
            if (CheckSeen(pokedex, POKEDEX_KIND_MALE, species) || CheckSeen(pokedex, POKEDEX_KIND_FEMALE, species)) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

u32 PokemonDex_GetSpindaPersonality(PokemonDexSave *pokedex, u32 index) {
    if (index == 0) {
        return pokedex->spindaPersonality;
    }
    return 0;
}

BOOL PokemonDex_IsCompleteNational(PokemonDexSave *pokedex) {
    if (PokemonDex_GetCaughtNoPermissive(pokedex) >= NATIONAL_DEX_COMPLETE) {
        return TRUE;
    }
    return FALSE;
}

BOOL PokemonDex_IsCompleteUnova(PokemonDexSave *pokedex, HeapID heapId) {
    if (PokemonDex_GetCaughtNoUnovaPermissive(pokedex, heapId) >= UNOVA_DEX_COMPLETE) {
        return TRUE;
    }
    return FALSE;
}

BOOL PokemonDex_IsSeenAllUnova(PokemonDexSave *pokedex, HeapID heapId) {
    if (PokemonDex_GetSeenNoUnovaPermissive(pokedex, heapId) >= UNOVA_DEX_COMPLETE) {
        return TRUE;
    }
    return FALSE;
}

// The counts without the mythical species, which the Pokédex is complete without
static u16 PokemonDex_GetCaughtNoPermissive(PokemonDexSave *pokedex) {
    int i;
    u16 count = 0;

    for (i = 1; i <= SPECIES_GENESECT; i++) {
        if (PokemonDex_IsCaught(pokedex, i) == TRUE && PML_PkmIsNationalDexExclude(i) == TRUE) {
            count++;
        }
    }
    return count;
}

static u16 PokemonDex_GetCaughtNoUnovaPermissive(PokemonDexSave *pokedex, HeapID heapId) {
    u16 i;
    u16 count = 0;
    u16 *table = PML_PersonalLoadRegionalDexTable(heapId, NULL);

    for (i = 1; i <= SPECIES_GENESECT; i++) {
        if (PokemonDex_IsCaught(pokedex, i) == TRUE && table[i] != REGIONAL_DEX_NONE &&
            PML_PkmIsRegionalDexExclude(i) == TRUE) {
            count++;
        }
    }
    GFL_HeapFree(table);
    return count;
}

static u16 PokemonDex_GetSeenNoUnovaPermissive(PokemonDexSave *pokedex, HeapID heapId) {
    u16 i;
    u16 count = 0;
    u16 *table = PML_PersonalLoadRegionalDexTable(heapId, NULL);

    for (i = 1; i <= SPECIES_GENESECT; i++) {
        if (PokemonDex_IsSeen(pokedex, i) == TRUE && table[i] != REGIONAL_DEX_NONE &&
            PML_PkmIsRegionalDexExclude(i) == TRUE) {
            count++;
        }
    }
    GFL_HeapFree(table);
    return count;
}

BOOL PokemonDex_HasLanguage(PokemonDexSave *pokedex, u16 species, u32 language) {
    if (language > LANGUAGE_KOREAN || language == 6 || language == 0) {
        return FALSE;
    }
    if (species > POKEDEX_LANGUAGE_SPECIES_MAX) {
        return FALSE;
    }
    if (language >= LANGUAGE_SPANISH) {
        language--;
    }
    return CheckBit(pokedex->languages, (species - 1) * POKEDEX_LANGUAGE_COUNT + (language - 1));
}

static u16 PokemonDex_LookupEvaluation(const PokemonDexEvaluation *table, int count) {
    int i;

    for (i = 0;; i++) {
        if (table[i].max == 0) {
            return table[i].value;
        }
        if (count <= table[i].max) {
            return table[i].value;
        }
    }
}

void PokemonDex_GetEvaluationParams(PokemonDexSave *pokedex, u16 mode, HeapID heapId, u16 *message, u16 *count,
                                    u16 *jingle) {
    static const PokemonDexEvaluation unovaJingles[] = {
        { 39, SEQ_ME_HYOUKA1 },  { 99, SEQ_ME_HYOUKA2 },  { 159, SEQ_ME_HYOUKA3 },
        { 229, SEQ_ME_HYOUKA4 }, { 296, SEQ_ME_HYOUKA5 }, { 0, SEQ_ME_HYOUKA6 },
    };
    static const PokemonDexEvaluation nationalJingles[] = {
        { 159, SEQ_ME_HYOUKA1 }, { 349, SEQ_ME_HYOUKA2 }, { 449, SEQ_ME_HYOUKA3 },
        { 549, SEQ_ME_HYOUKA4 }, { 635, SEQ_ME_HYOUKA5 }, { 0, SEQ_ME_HYOUKA6 },
    };
    static const PokemonDexEvaluation unovaSeenMessages[] = {
        { 14, 4 },   { 29, 5 },   { 44, 6 },   { 64, 7 },   { 84, 8 },   { 104, 9 },  { 134, 10 }, { 164, 11 },
        { 194, 12 }, { 224, 13 }, { 244, 14 }, { 264, 15 }, { 284, 16 }, { 296, 17 }, { 0, 17 },
    };
    static const PokemonDexEvaluation unovaCaughtMessages[] = {
        { 14, 19 },  { 29, 20 },  { 44, 21 },  { 64, 22 },  { 84, 23 },  { 104, 24 }, { 134, 25 }, { 164, 26 },
        { 194, 27 }, { 224, 28 }, { 244, 29 }, { 264, 30 }, { 284, 31 }, { 296, 32 }, { 0, 32 },
    };
    static const PokemonDexEvaluation nationalCaughtMessages[] = {
        { 49, 44 },  { 104, 45 }, { 164, 46 }, { 229, 47 }, { 289, 48 }, { 344, 49 },
        { 394, 50 }, { 444, 51 }, { 494, 52 }, { 529, 53 }, { 559, 54 }, { 579, 55 },
        { 599, 56 }, { 614, 57 }, { 629, 58 }, { 635, 59 }, { 0, 59 },
    };

    PokemonDex_IsNationalObtained(pokedex);
    *message = 5;
    *count = 0;
    *jingle = SEQ_ME_HYOUKA1;
    switch (mode) {
    case POKEDEX_EVALUATION_REGIONAL_CAUGHT:
        *count = PokemonDex_GetCaughtNoUnova(pokedex, heapId);
        if (PokemonDex_IsCompleteUnova(pokedex, heapId) == TRUE) {
            *message = 33;
            *jingle = SEQ_ME_HYOUKA6;
            return;
        }
        *message = PokemonDex_LookupEvaluation(unovaCaughtMessages, *count);
        *jingle = PokemonDex_LookupEvaluation(unovaJingles, PokemonDex_GetCaughtNoUnovaPermissive(pokedex, heapId));
        break;
    case POKEDEX_EVALUATION_REGIONAL_SEEN:
        *count = PokemonDex_GetSeenNoUnova(pokedex, heapId);
        if (PokemonDex_IsSeenAllUnova(pokedex, heapId) == TRUE) {
            *message = 18;
            *jingle = SEQ_ME_HYOUKA6;
            return;
        }
        *message = PokemonDex_LookupEvaluation(unovaSeenMessages, *count);
        *jingle = PokemonDex_LookupEvaluation(unovaJingles, PokemonDex_GetSeenNoUnovaPermissive(pokedex, heapId));
        break;
    case POKEDEX_EVALUATION_NATIONAL_CAUGHT:
        *count = PokemonDex_GetCaughtNumber(pokedex, heapId);
        if (PokemonDex_IsCompleteNational(pokedex) == TRUE) {
            *message = 60;
            *jingle = SEQ_ME_HYOUKA6;
            return;
        }
        *message = PokemonDex_LookupEvaluation(nationalCaughtMessages, *count);
        *jingle = PokemonDex_LookupEvaluation(nationalJingles, PokemonDex_GetCaughtNoPermissive(pokedex));
        break;
    }
}
