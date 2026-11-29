#ifndef POKEBW2_PML_PML_CHATOT_VOICE_H
#define POKEBW2_PML_PML_CHATOT_VOICE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Chatot's recorded cry, save block 0x24: 2000 samples of four bits
#define CHATOT_VOICE_SAMPLES 2000
// The decoded cry: every sample four times, a second of sound, with silence after it
#define CHATOT_VOICE_DECODED_SAMPLES (CHATOT_VOICE_SAMPLES * 4)
#define CHATOT_VOICE_DECODED_SIZE 8180

struct ChatotVoice {
    BOOL exists;
    u8 voice[CHATOT_VOICE_SAMPLES / 2];
};

u32 ChatotVoice_GetSize(void);
void initChatotChatter(ChatotVoice *chatter);
ChatotVoice *allocChatotChatterBlk(HeapID heapId);
ChatotVoice *getChatterBlockAddress(SaveControl *save);
BOOL doesChatotExist(ChatotVoice *chatter);
void setChatotNotPresent(ChatotVoice *chatter);
void setChatotPresent(ChatotVoice *chatter);
void *getChatterVoice(ChatotVoice *chatter);
// Decodes a recorded cry into CHATOT_VOICE_DECODED_SIZE signed 8-bit samples
void ChatotVoice_Decode(s8 *dest, const s8 *src);
// Stores a recording of CHATOT_VOICE_DECODED_SAMPLES signed 8-bit samples as the cry
void ChatotVoice_Encode(ChatotVoice *chatter, const s8 *src);
void moveChatter(ChatotVoice *dest, const ChatotVoice *src);
// Forgets the recorded cry once no Chatot is in the party
void checkChatotInParty(ChatotVoice *chatter, PokemonParty *party);
// What a Chatter with the cry does, drawn from the cry: 0 for nothing, or 1 or 2
u8 ChatotVoice_GetChatterEffect(ChatotVoice *chatter);

#endif // POKEBW2_PML_PML_CHATOT_VOICE_H
