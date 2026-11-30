#ifndef POKEBW2_COMMUNICATION_UNION_UNION_MESSAGE_H
#define POKEBW2_COMMUNICATION_UNION_UNION_MESSAGE_H

#include "types.h"
#include "communication/union/union_comm.h"
#include "field/map/map.h"
#include "pml/pml_pokemon_regulation.h"
#include "struct_decls.h"

// union_msg.c, overlay 34, which the ROM names: the Union Room's messages, menus and their tables. Names are not
// swan's. The first functions are lookups of message IDs, by gender, language or a random pick

// Main code that overlay 34 is the only user of yet
StringBuf *makeStringBufferLoadBattleTypeText(Regulation *regulation, HeapID heapId);

// The message IDs of the Union Room's texts, for a gender (0 or 1) or a language. The tables are of two IDs
u16 UnionMessage_GetNoReplyMessage(UnionSystem *unisys);
u16 UnionMessage_GetContactGreetingMessage(u8 gender);
u16 UnionMessage_GetJustAskMessage(u8 gender);
u16 UnionMessage_GetBusyMessage(u8 gender);
u16 UnionMessage_GetShowCardMessage(unsigned int row, u8 gender);
u16 UnionMessage_GetCardMissingMessage(unsigned int row, u8 gender);
u16 UnionMessage_GetOfferMessage(unsigned int row);
u16 UnionMessage_GetDeclinedMessage(unsigned int row);
u16 UnionMessage_GetWhatToDoMessage(u8 gender);
u16 UnionMessage_GetBattleStartMessage(u8 gender);
u16 UnionMessage_GetOnePokemonCannotTradeMessage(u8 gender);
u16 UnionMessage_GetNeedEggMessage(u8 gender);
u16 UnionMessage_GetEggCannotTradeMessage(UnionSystem *unisys);
u16 UnionMessage_GetEggCannotTradeResultMessage(UnionSystem *unisys);
u16 UnionMessage_GetBattleChatMessage(u8 gender);
u16 UnionMessage_GetBusyTrainerMessage(u8 gender);
u16 UnionMessage_GetCardChatMessage(u8 gender);
u16 UnionMessage_GetDrawChatMessage(u8 gender);
u16 UnionMessage_GetTradeChatMessage(u8 gender);
u16 UnionMessage_GetSpinTradeChatMessage(u8 gender);
u16 UnionMessage_GetJoinMultiBattleMessage(u8 gender);
u16 UnionMessage_GetJoinSpinTradeMessage(u8 gender);
u16 UnionMessage_GetJoinDrawMessage(u8 gender);
u16 UnionMessage_GetBattleDeclineMessage(u8 gender);
u16 UnionMessage_GetEggTradeDeclineMessage(u8 gender);
u16 UnionMessage_GetDrawDeclineMessage(u8 gender);
u16 UnionMessage_GetNoEggMessage(u8 gender);
u16 UnionMessage_GetTargetEggCannotTradeMessage(u8 gender);
u16 UnionMessage_GetEggTradeAcceptMessage(u8 gender);
u16 UnionMessage_GetSpinTradeStartMessage(u8 gender);
u16 UnionMessage_GetEggTradeBusyMessage(u8 gender);
u16 UnionMessage_GetDrawAcceptMessage(u8 gender);
u16 UnionMessage_GetDrawStartMessage(u8 gender);
u16 UnionMessage_GetDrawBusyMessage(u8 gender);
u16 UnionMessage_GetBattleAcceptMessage(u8 gender);
u16 UnionMessage_GetMultiBattleStartMessage(u8 gender);
u16 UnionMessage_GetBattleBusyMessage(u8 gender);
// The message of a trainer card's origin: nothing, another country, another province or the same
u32 UnionMessage_GetOriginMessage(UnionSystem *unisys, u8 country, u8 province);
// The most players an activity takes: 2, 4 for a multi battle, 5 for drawing and the spin trade (0 past the table)
s32 UnionMessage_GetActivityPlayerCount(s32 index);
// Frees the message system, the menus and the windows
void UnionMessage_FreeAll(UnionSystem *unisys);
// Creates the message system (the message data, the stream window, the word set) or reopens its window
void UnionMessage_CreateMessageSystem(UnionSystem *unisys, Field *field);
void UnionMessage_PrintMessage(UnionSystem *unisys, u32 messageId);
BOOL UnionMessage_IsPrintDone(UnionSystem *unisys);
// Creates the message system, sets the words and prints a message
void UnionMessage_CreateAndPrint(UnionSystem *unisys, Field *field, u32 messageId);
void UnionMessage_CreateYesNumber(UnionSystem *unisys, Field *field);
void UnionMessage_FreeYesNumber(UnionSystem *unisys);
BOOL UnionMessage_UpdateYesNumber(UnionSystem *unisys, BOOL *yes);
void UnionMessage_CreateMainMenu(UnionSystem *unisys, Field *field);
void UnionMessage_FreeMainMenu(UnionSystem *unisys);
s32 UnionMessage_UpdateMainMenu(UnionSystem *unisys, Field *field);
// The battle formats, the index sRuleResult and ruleSelect[0] hold: the format menu's four, and the multi battle of the
// four-player menu, which has no row of its own
enum {
    UNION_BATTLE_FORMAT_SINGLE,
    UNION_BATTLE_FORMAT_DOUBLE,
    UNION_BATTLE_FORMAT_TRIPLE,
    UNION_BATTLE_FORMAT_ROTATION,
    UNION_BATTLE_FORMAT_MULTI,
    UNION_BATTLE_FORMAT_COUNT,
};

// The menus of the battle rules, the kinds of UnionMessage_CreateRuleMenu: the number of players, then for two players
// the summary and its format, rules and Wonder Launcher submenus, and for four the summary and its rules and Wonder
// Launcher submenus
enum {
    UNION_RULE_MENU_PLAYERS,
    UNION_RULE_MENU_TWO,
    UNION_RULE_MENU_FORMAT,
    UNION_RULE_MENU_RULES,
    UNION_RULE_MENU_LAUNCHER,
    UNION_RULE_MENU_FOUR,
    UNION_RULE_MENU_FOUR_RULES,
    UNION_RULE_MENU_FOUR_LAUNCHER,
};

void UnionMessage_CreateRuleMenu(UnionSystem *unisys, Field *field, int kind, u8 *ruleSelect);
void UnionMessage_FreeRuleMenu(UnionSystem *unisys);
u32 UnionMessage_UpdateRuleMenu(UnionSystem *unisys, BOOL *picked, u8 *ruleSelect, BOOL *isFinal, Field *field);
void UnionMessage_CreateInfoWindow(UnionSystem *unisys, Field *field);
void UnionMessage_FreeInfoWindow(UnionSystem *unisys);
// The regulation's rules in a window, with the Wonder Launcher when hasLauncher is 1, under its title (mode 0), or
// with the party (1) or the Battle Box (2) checked against them
void UnionMessage_CreateRulesWindow(UnionSystem *unisys, Field *field, u32 okMask, u32 hasLauncher, u32 mode);
BOOL UnionMessage_IsRulesPrinted(UnionSystem *unisys, Field *field);
void UnionMessage_FreeRulesWindow(UnionSystem *unisys);

#endif // POKEBW2_COMMUNICATION_UNION_UNION_MESSAGE_H
