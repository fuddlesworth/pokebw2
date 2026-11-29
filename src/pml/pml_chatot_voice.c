// The ROM names this file perapvoice.c.
#include "types.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/mi.h"
#include "pml/pml_chatot_voice.h"
#include "pml/pml_pokemon_party.h"
#include "system/save_data/save_data_save_control.h"

// The Chatot's recorded cry (Perap is Chatot's Japanese name). The name is the ROM's string. Block 0x24.

u32 ChatotVoice_GetSize(void) {
    return sizeof(ChatotVoice);
}

void initChatotChatter(ChatotVoice *chatter) {
    MIi_CpuClear32(0, chatter, sizeof(ChatotVoice));
    chatter->exists = FALSE;
}

ChatotVoice *allocChatotChatterBlk(HeapID heapId) {
    ChatotVoice *chatter = GFL_HeapAllocate(heapId, sizeof(ChatotVoice), TRUE, "perapvoice.c", 87);

    initChatotChatter(chatter);
    return chatter;
}

ChatotVoice *getChatterBlockAddress(SaveControl *save) {
    return SaveControl_GetBlockPtr(save, SAVE_BLOCK_CHATTER);
}

BOOL doesChatotExist(ChatotVoice *chatter) {
    return chatter->exists;
}

void setChatotNotPresent(ChatotVoice *chatter) {
    chatter->exists = FALSE;
}

void setChatotPresent(ChatotVoice *chatter) {
    chatter->exists = TRUE;
}

void *getChatterVoice(ChatotVoice *chatter) {
    return chatter->voice;
}

static inline s8 ChatotVoice_DecodeSample(u8 nibble) {
    s8 sample = nibble - 8;
    return sample << 4;
}

void ChatotVoice_Decode(s8 *dest, const s8 *src) {
    int i;
    int pos = 0;
    int j;
    s8 sample;

    for (i = 0; i < CHATOT_VOICE_SAMPLES / 2; i++) {
        sample = ChatotVoice_DecodeSample(src[i] & 0xf);
        for (j = 0; j < 4; j++) {
            dest[pos + j] = sample;
        }
        sample = ChatotVoice_DecodeSample(src[i] >> 4);
        for (j = 4; j < 8; j++) {
            dest[pos + j] = sample;
        }
        pos += 8;
    }
    for (i = CHATOT_VOICE_DECODED_SAMPLES; i < CHATOT_VOICE_DECODED_SIZE; i++) {
        dest[i] = 0;
    }
}

void ChatotVoice_Encode(ChatotVoice *chatter, const s8 *src) {
    int i;
    int pos = 0;
    s8 sample;
    u8 nibble;

    chatter->exists = TRUE;
    for (i = 0; i < CHATOT_VOICE_DECODED_SAMPLES; i += 8) {
        sample = src[i] / 16;
        chatter->voice[pos] = sample + 8;
        sample = src[i + 4] / 16;
        nibble = sample + 8;
        chatter->voice[pos] |= nibble << 4;
        pos++;
    }
}

void moveChatter(ChatotVoice *dest, const ChatotVoice *src) {
    MI_CpuCopy8(src, dest, sizeof(ChatotVoice));
}

void checkChatotInParty(ChatotVoice *chatter, PokemonParty *party) {
    int i;
    int count = PokemonParty_GetPkmCount(party);

    for (i = 0; i < count; i++) {
        if (PokemonParty_GetParam(PokemonParty_GetPkm(party, i), PKM_PARAM_SPECIES, NULL) == SPECIES_CHATOT) {
            return;
        }
    }
    setChatotNotPresent(chatter);
}

u8 ChatotVoice_GetChatterEffect(ChatotVoice *chatter) {
    u8 value;

    if (doesChatotExist(chatter) == TRUE) {
        value = chatter->voice[100] ^ chatter->voice[500] ^ chatter->voice[700];
        if (value < 100) {
            return 1;
        }
        if (value >= 150 && value < 256) {
            return 2;
        }
    }
    return 0;
}
