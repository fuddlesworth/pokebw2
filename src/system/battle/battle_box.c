#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/text_banks.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "pml/pml_pokemon_party.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_save_control.h"
#include "text/system/box.h"

// The battle box: the box of six Pokémon kept for link and Wi-Fi battles, with its name and the flags that lock
// it. The ROM has no string for the file, so the name is a guess (swan's getBattleBox). Block 0x31.

static void copyPkmIntoBattleBox(BattleBoxSave *battleBox, u32 box, u32 slot, const BoxPkm *pkm);

u32 BattleBoxSave_GetSize(void) {
    return sizeof(BattleBoxSave);
}

void BattleBoxSave_Init(BattleBoxSave *battleBox) {
    u32 i;
    MessageData *messageData;

    MI_CpuFill8(battleBox, 0, sizeof(BattleBoxSave));
    for (i = 0; i < BATTLE_BOX_SLOTS; i++) {
        PML_PkmInit(&battleBox->pkm[0][i]);
    }
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BOX, HEAPID_USER);
    if (messageData != NULL) {
        GFL_MessageDataLoadRawString(messageData, Box_Text_Box1, battleBox->name, BATTLE_BOX_NAME_LENGTH);
        GFL_MessageDataFree(messageData);
    }
}

BattleBoxSave *getBattleBox(SaveControl *save) {
    return SaveControl_GetBlockPtr(save, SAVE_BLOCK_BATTLE_BOX);
}

static void copyPkmIntoBattleBox(BattleBoxSave *battleBox, u32 box, u32 slot, const BoxPkm *pkm) {
    battleBox->pkm[box][slot] = *pkm;
}

PokemonParty *convertBoxedPokemonSetToParty(BattleBoxSave *battleBox, HeapID heapId) {
    u32 i;
    PokemonParty *party = PokemonParty_Create(heapId);

    PokemonParty_InitCore(party, BATTLE_BOX_SLOTS);
    for (i = 0; i < BATTLE_BOX_SLOTS; i++) {
        BoxPkm *boxPkm = getBoxSlotAddress(battleBox, 0, i);
        PartyPkm *pkm;

        if (!PML_PkmGetParam(boxPkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            break;
        }
        pkm = boxPkmRegenToPartyPkm(boxPkm, HEAPID_TAIL(heapId));
        PokemonParty_AddPkm(party, pkm);
        GFL_HeapFree(pkm);
    }
    return party;
}

void copySelectedPkmToBattleBlk(BattleBoxSave *battleBox, PokemonParty *party) {
    u32 i;

    for (i = 0; i < BATTLE_BOX_SLOTS; i++) {
        PML_PkmInit(&battleBox->pkm[0][i]);
    }
    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        copyPkmIntoBattleBox(battleBox, 0, i, PokemonParty_ToBoxPkm(PokemonParty_GetPkm(party, i)));
    }
}

BOOL BattleBoxSave_HasPkm(BattleBoxSave *battleBox) {
    BOOL result = FALSE;

    if (PML_PkmGetParam(getBoxSlotAddress(battleBox, 0, 0), PKM_PARAM_SPECIES_VALID, NULL)) {
        result = TRUE;
    }
    return result;
}

void BattleBoxSave_SetFlags(BattleBoxSave *battleBox, u32 mask) {
    battleBox->flags |= (u16)mask;
}

void BattleBoxSave_ClearFlags(BattleBoxSave *battleBox, u32 mask) {
    battleBox->flags &= (u16)~mask;
}

BoxPkm *getBoxSlotAddress(BattleBoxSave *battleBox, u32 box, u32 slot) {
    return &battleBox->pkm[box][slot];
}

BOOL BattleBoxSave_CheckFlags(BattleBoxSave *battleBox, u16 flags) {
    if (battleBox->flags & flags) {
        return TRUE;
    }
    return FALSE;
}
