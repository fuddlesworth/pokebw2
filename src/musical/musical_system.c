#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/heap/heap.h"
#include "musical/musical_system.h"
#include "pml/pml_pokemon_party.h"
#include "system/save_data/save_data_save_control.h"

// The six files within each musical program archive; separate from the sound pointer slots
enum {
    MUSICAL_PROGRAM_FILE_DATA = 0,
    MUSICAL_PROGRAM_FILE_MESSAGES = 1,
    MUSICAL_PROGRAM_FILE_SCRIPT = 2,
    MUSICAL_PROGRAM_FILE_SOUND_BANK = 3,
    MUSICAL_PROGRAM_FILE_SOUND_SEQUENCE = 4,
    MUSICAL_PROGRAM_FILE_SOUND_WAVE_ARCHIVE = 5,
};

// Overlay 210's musical_system.c, named after its string: the musical's Pokémon and the program's data

// The four built-in programs are one file each of ARCID_MUSICAL_PROGRAM. The first program that is the downloaded one,
// read from the save data
#define MUSICAL_PROGRAM_DOWNLOAD 4

BOOL MusicalSystem_CanJoin(PartyPkm *pkm) {
    BOOL result = FALSE;

    // Whether it is an egg
    if (PokemonParty_GetParam(pkm, PKM_PARAM_EGG_OR_BAD_EGG, NULL) == TRUE) {
        return result;
    }
    if (hasPokemonChangedForm(PokemonParty_GetBoxPkm(pkm)) != TRUE) {
        result = TRUE;
    }
    return result;
}

MusicalPokemon *MusicalSystem_InitPokemonFromPkm(PartyPkm *pkm, HeapID heapId) {
    int i;
    MusicalPokemon *pokemon = GFL_HeapAllocate(heapId, sizeof(MusicalPokemon), TRUE, "musical_system.c", 147);

    pokemon->owner = MUSICAL_POKEMON_OWNER_NONE;
    pokemon->pkm = pkm;
    pokemon->points = 0;
    for (i = 0; i < 9; i++) {
        pokemon->equips[i].itemId = MUSICAL_ITEM_NONE;
        pokemon->equips[i].rotation = 0;
        pokemon->likedEquips[i] = FALSE;
    }
    pokemon->species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    pokemon->sex = PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
    pokemon->form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    pokemon->rare = PokemonParty_IsRare(pkm);
    pokemon->personality = PokemonParty_GetParam(pkm, PKM_PARAM_PID, NULL);
    return pokemon;
}

MusicalPokemon *MusicalSystem_InitPokemon(u16 species, u8 sex, u8 form, u8 rare, u32 personality, HeapID heapId) {
    int i;
    MusicalPokemon *pokemon = GFL_HeapAllocate(heapId, sizeof(MusicalPokemon), TRUE, "musical_system.c", 171);

    pokemon->owner = MUSICAL_POKEMON_OWNER_NONE;
    pokemon->pkm = NULL;
    pokemon->points = 0;
    for (i = 0; i < 9; i++) {
        pokemon->equips[i].itemId = MUSICAL_ITEM_NONE;
        pokemon->equips[i].rotation = 0;
        pokemon->likedEquips[i] = FALSE;
    }
    for (i = 0; i < 4; i++) {
        pokemon->kindPoints[i] = 0;
    }
    pokemon->handPropUse = 0;
    pokemon->species = species;
    pokemon->sex = sex;
    pokemon->form = form;
    pokemon->rare = rare;
    pokemon->personality = personality;
    return pokemon;
}

Ov210Work *MusicalSystem_InitProgramData(HeapID heapId) {
    Ov210Work *work = GFL_HeapAllocate(heapId, sizeof(Ov210Work), FALSE, "musical_system.c", 200);

    work->programData = NULL;
    work->messageArc = NULL;
    work->script = NULL;
    work->soundData = NULL;
    work->sound[MUSICAL_SOUND_SEQUENCE] = NULL;
    work->sound[MUSICAL_SOUND_BANK] = NULL;
    work->sound[MUSICAL_SOUND_WAVE_ARCHIVE] = NULL;
    return work;
}

void MusicalSystem_FreeProgramData(Ov210Work *work) {
    if (work->programData != NULL) {
        GFL_HeapFree(work->programData);
    }
    if (work->messageArc != NULL) {
        GFL_HeapFree(work->messageArc);
    }
    if (work->script != NULL) {
        GFL_HeapFree(work->script);
    }
    if (work->soundData != NULL) {
        GFL_HeapFree(work->soundData);
    }
    GFL_HeapFree(work);
}

void MusicalSystem_LoadProgramData(Ov210Work *work, SaveControl *save, GameData *gameData, u8 program, HeapID heapId) {
    MusicalDistributionWork *download;
    ArcTool *arc;
    u32 sequenceSize;
    u32 bankSize;
    u32 waveArchiveSize;
    u32 *soundData;

    work->program = program;
    if (program >= MUSICAL_PROGRAM_DOWNLOAD) {
        download = MusicalDistribution_Load(gameData, heapId);
        arc = GFL_ArcSystemCreateMemoryHandle(MusicalDistribution_GetData(download),
                                              MusicalDistribution_GetDataSize(download), HEAPID_TAIL(heapId));
    } else {
        arc = GFL_ArcSystemCreateFileHandle(ARCID_MUSICAL_PROGRAM + program, HEAPID_TAIL(heapId));
    }

    work->programData = GFL_ArcToolReadHeapNewLZGetLen(arc, MUSICAL_PROGRAM_FILE_DATA, FALSE, heapId, &work->size[0]);
    work->messageArc =
        GFL_ArcToolReadHeapNewLZGetLen(arc, MUSICAL_PROGRAM_FILE_MESSAGES, FALSE, heapId, &work->size[1]);
    work->script = GFL_ArcToolReadHeapNewLZGetLen(arc, MUSICAL_PROGRAM_FILE_SCRIPT, FALSE, heapId, &work->size[2]);

    sequenceSize = GFL_ArcToolGetDataLength(arc, MUSICAL_PROGRAM_FILE_SOUND_SEQUENCE);
    bankSize = GFL_ArcToolGetDataLength(arc, MUSICAL_PROGRAM_FILE_SOUND_BANK);
    waveArchiveSize = GFL_ArcToolGetDataLength(arc, MUSICAL_PROGRAM_FILE_SOUND_WAVE_ARCHIVE);
    work->soundDataSize = sequenceSize + 12 + bankSize + waveArchiveSize;
    soundData = GFL_HeapAllocate(heapId, work->soundDataSize, TRUE, "musical_system.c", 266);
    work->soundData = soundData;
    work->sound[MUSICAL_SOUND_SEQUENCE] = soundData + 3;
    work->sound[MUSICAL_SOUND_BANK] = (void *)((u32)work->sound[MUSICAL_SOUND_SEQUENCE] + sequenceSize);
    work->sound[MUSICAL_SOUND_WAVE_ARCHIVE] =
        (void *)((u32)work->sound[MUSICAL_SOUND_SEQUENCE] + sequenceSize + bankSize);
    soundData[MUSICAL_SOUND_SEQUENCE] = sequenceSize;
    soundData[MUSICAL_SOUND_BANK] = bankSize;
    soundData[MUSICAL_SOUND_WAVE_ARCHIVE] = waveArchiveSize;
    GFL_ArcToolRead(arc, MUSICAL_PROGRAM_FILE_SOUND_SEQUENCE, work->sound[MUSICAL_SOUND_SEQUENCE]);
    GFL_ArcToolRead(arc, MUSICAL_PROGRAM_FILE_SOUND_BANK, work->sound[MUSICAL_SOUND_BANK]);
    GFL_ArcToolRead(arc, MUSICAL_PROGRAM_FILE_SOUND_WAVE_ARCHIVE, work->sound[MUSICAL_SOUND_WAVE_ARCHIVE]);
    GFL_ArcToolFree(arc);

    if (program >= MUSICAL_PROGRAM_DOWNLOAD) {
        MusicalDistribution_Free(download);
    }
}
