#ifndef POKEBW2_ENTRALINK_ENTRALINK_PDW_POSTMAN_H
#define POKEBW2_ENTRALINK_ENTRALINK_PDW_POSTMAN_H

// The postman of overlay 33's pdw_postman.c, who hands out the items sent from the Pokémon Dream World and the
// mystery gifts. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where it has them

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/game/game_event.h"
#include "system/player/player_mystery_data.h"

// An item sent from the Dream World and the number of it
typedef struct {
    u16 item;
    u16 quantity;
} PdwPostmanItem;

// The window that lists up to 7 of the items
typedef struct {
    u16 heapId;
    Field *field;
    MessageData *messages;
    MoneyWindow *window;
    MessageBGCursor *cursor;
    WordSet *wordSet;
    StringBuf *first;
    StringBuf *second;
    s32 count;
    PdwPostmanItem *items;
} PdwPostmanItemWindow;

// The event that shows the items 7 at a time
typedef struct {
    Field *field;
    PdwPostmanItemWindow *window;
    PdwPostmanItem *items;
    u32 count;
    u16 index;
} PdwPostmanItemEvent;

// What the postman does for each kind of mystery gift, in order of MysteryGift.kind
typedef struct {
    u32 kind;
    BOOL (*canReceive)(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
    void (*receive)(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
    // What the gift is to the script: 1 a Pokémon, 2 an egg, 3 an item, 4 the Liberty Pass, 5 a Pass Power, 6 a
    // one-shot power
    u32 (*getReceiveType)(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
    // These set the words of the message on receiving the gift and of the one after it, and return the message
    u32 (*prepareMessage)(WordSet *wordSet, MysteryGift *gift, FieldScriptEnv *env);
    u32 (*prepareFollowUpMessage)(WordSet *wordSet, MysteryGift *gift, FieldScriptEnv *env);
} PdwPostmanGiftHandler;

PdwPostmanItemWindow *PdwPostman_CreateListWindow(Field *field, PdwPostmanItem *items, u32 count);
void PdwPostman_DeleteListWindow(PdwPostmanItemWindow *work);
void PdwPostman_PrintListWindow(PdwPostmanItemWindow *work);
GameEventReturnCode PdwPostman_ListEvent(GameEvent *event, u32 *state, void *data);
PdwPostmanItem *PdwPostman_CreateReceivableList(GameData *gameData, HeapID heapId, DreamWorldSave *dreamWorld,
                                                u32 *count);
void PdwPostman_ReceiveItems(GameData *gameData, HeapID heapId, DreamWorldSave *dreamWorld);
u32 PdwPostman_CountUnreceivable(GameData *gameData, HeapID heapId, DreamWorldSave *dreamWorld);
u16 PdwPostman_GetUnreceivableItem(GameData *gameData, HeapID heapId, DreamWorldSave *dreamWorld, u32 position);
GameEvent *PdwPostman_CreateListEvent(GameSystem *gsys);
BOOL ScriptCommand_PdwPostman_MysteryGifts(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommandPokemonField_CanReceiveGift(u32 kind, FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
u32 ScriptCommandPokemonField_PrepareGiftReceiveMessage(u32 kind, MysteryGift *gift, FieldScriptEnv *env);
u32 ScriptCommandPokemonField_PrepareGiftFollowUpMessage(u32 kind, MysteryGift *gift, FieldScriptEnv *env);
BOOL ScriptCommandPokemonField_ReceiveGift(u32 kind, FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
u32 ScriptCommandPokemonField_GetGiftReceiveType(u32 kind, FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
u16 GetActorIDOfMysteryGiftDeliveryMan(Field *field, GameData *gameData);
u16 IsMysteryGiftDeliveryManActorAvailable(Field *field);
FieldActor *FindMysteryGiftDeliveryManActor(Field *field);
s32 FindMysteryGiftDeliveryManNPCID(GameData *gameData);
BOOL ScriptCommandPokemonField_IsLibertyPassGift(MysteryGift *gift, u8 kind);
u32 ScriptCommandPokemonField_IsLandorusTherianGift(FieldScriptEnv *env, MysteryGift *gift, u8 kind);
PartyPkm *ScriptCommandPokemonField_CreateGiftMon(FieldScriptEnv *env, MysteryGift *gift);
BOOL doesPartyHaveSpace(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
void ScriptCommandPokemonField_ReceiveGiftMon(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
u32 ScriptCommandPokemonField_GetGiftMonReceiveType(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
u32 ScriptCommandPokemonField_PrepareGiftMonMessage(WordSet *wordSet, MysteryGift *gift, FieldScriptEnv *env);
u32 ScriptCommandPokemonField_PrepareGiftMonFollowUpMessage(WordSet *wordSet, MysteryGift *gift, FieldScriptEnv *env);
BOOL ScriptCommandPokemonField_CanReceiveGiftItem(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
void ScriptCommandPokemonField_ReceiveGiftItem(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
u32 ScriptCommandPokemonField_GetGiftItemReceiveType(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
u32 ScriptCommandPokemonField_PrepareGiftItemMessage(WordSet *wordSet, MysteryGift *gift, FieldScriptEnv *env);
u32 ScriptCommandPokemonField_PrepareGiftItemFollowUpMessage(WordSet *wordSet, MysteryGift *gift, FieldScriptEnv *env);
BOOL ScriptCommandPokemonField_CanReceiveGiftFlag(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
void ScriptCommandPokemonField_ReceiveGiftFlag(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
u32 ScriptCommandPokemonField_GetGiftFlagReceiveType(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
u32 ScriptCommandPokemonField_PrepareGiftFlagMessage(WordSet *wordSet, MysteryGift *gift, FieldScriptEnv *env);
u32 ScriptCommandPokemonField_PrepareGiftFlagFollowUpMessage(WordSet *wordSet, MysteryGift *gift, FieldScriptEnv *env);
u8 ScriptCommandPokemonField_GetGiftOneShotPower(MysteryGift *gift);
BOOL ScriptCommandPokemonField_CanReceiveGiftOneShot(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
void ScriptCommandPokemonField_ReceiveGiftOneShot(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
u32 ScriptCommandPokemonField_GetGiftOneShotReceiveType(FieldScriptEnv *env, GameData *gameData, MysteryGift *gift);
u32 ScriptCommandPokemonField_PrepareGiftOneShotMessage(WordSet *wordSet, MysteryGift *gift, FieldScriptEnv *env);
u32 ScriptCommandPokemonField_PrepareGiftOneShotFollowUpMessage(WordSet *wordSet, MysteryGift *gift,
                                                                FieldScriptEnv *env);
MysteryGift *PdwPostman_GetMysteryCard(MysteryGiftSave *save, u32 slot, MysteryGift *gift);
MysteryGift *PdwPostman_FindMysteryCard(MysteryGiftSave *save, u32 *slot, MysteryGift *gift);
void PdwPostman_SetCardDelivered(MysteryGiftSave *save, u32 slot);
u8 PdwPostman_GetMysteryCardKind(MysteryGiftSave *save);

// The gift category returned to the delivery script.
enum {
    PDW_POSTMAN_RECEIVE_TYPE_NONE = 0,
    PDW_POSTMAN_RECEIVE_TYPE_POKEMON = 1,
    PDW_POSTMAN_RECEIVE_TYPE_EGG = 2,
    PDW_POSTMAN_RECEIVE_TYPE_ITEM = 3,
    PDW_POSTMAN_RECEIVE_TYPE_LIBERTY_PASS = 4,
    PDW_POSTMAN_RECEIVE_TYPE_PASS_POWER = 5,
    PDW_POSTMAN_RECEIVE_TYPE_ONE_SHOT = 6,
};

#endif // POKEBW2_ENTRALINK_ENTRALINK_PDW_POSTMAN_H
