#ifndef POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_VIEW_H
#define POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_VIEW_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "pml/pml_regulation.h"
#include "struct_decls.h"
#include "system/player/player_my_status.h"
#include "system/ui/ui_print_system.h"

// Overlay 262's wifibattlematch_view.c, named after the ROM's string: the backdrop of the Wi-Fi and live competition
// screens and what they show on it, the digital cards, the other player's card, the link icon and the team list. See
// wifibattlematch_graphic.h for the overlay

// The BG graphics and OBJ resources that the screens share, and their animated palette
typedef struct WifiBattleMatchResource WifiBattleMatchResource;
// A player's digital card, of the Wi-Fi competition's or of the live one's, and the rank card
typedef struct WifiBattleMatchCard WifiBattleMatchCard;
typedef struct WifiBattleMatchPartnerCard WifiBattleMatchPartnerCard;
typedef struct WifiBattleMatchTeamList WifiBattleMatchTeamList;
typedef struct WifiBattleMatchLinkIcon WifiBattleMatchLinkIcon;

enum {
    WIFIBATTLEMATCH_CARD_PAGE_REGISTERED = 0,
    WIFIBATTLEMATCH_CARD_PAGE_UNREGISTERED = 1,
    WIFIBATTLEMATCH_CARD_PAGE_EMPTY = 2,
};

enum {
    WIFIBATTLEMATCH_BG_WIFI_COMPETITION = 0,
    WIFIBATTLEMATCH_BG_CHAMPIONSHIP = 1,
    WIFIBATTLEMATCH_BG_RANDOM = 2,
    WIFIBATTLEMATCH_BG_CARD = 3,
};

enum {
    WIFIBATTLEMATCH_PARTNER_CARD_WIFI_COMPETITION = 0,
    WIFIBATTLEMATCH_PARTNER_CARD_LIVE = 1,
    WIFIBATTLEMATCH_PARTNER_CARD_RATING = 2,
    WIFIBATTLEMATCH_PARTNER_CARD_FREE = 3,
};

// What the digital card is made from, for the Wi-Fi competition and for the live one
typedef struct {
    // The entry's data, which starts with the player's name
    u8 data[0x92];
    u8 padding92[2];
    // Dates, as the year since 2000, the month and the day in the bytes from the top
    u32 startDate;
    u32 endDate;
    // The player's appearance (PlayerInfo_GetUnionView)
    u32 look;
    u16 rating;
    u8 paddingA2[2];
    u32 matchCount;
    // The competition's maximum battles, which the Wi-Fi card never fills (always 0), parallel to
    // WifiBattleMatchLiveCardInfo.maxBattles
    u16 maxBattles;
    // Field 11 of the entry, which picks the card's colors
    u16 variant;
} WifiBattleMatchWifiCardInfo;

typedef struct {
    u8 data[0x92];
    u8 padding92[2];
    u32 startDate;
    u32 endDate;
    u32 look;
    u16 wins;
    u16 losses;
    u16 matchCount;
    u16 maxBattles;
    // Field 11 of the entry, which picks the card's colors
    u16 variant;
    u8 paddingAA[2];
} WifiBattleMatchLiveCardInfo;

// What the rank card shows
typedef struct {
    // The message of the title is this plus 2
    u32 titleMessage;
    u16 rating;
    u8 padding6[2];
    // The player's appearance
    u32 look;
    u32 matchCount;
    u16 wins;
    u16 losses;
} WifiBattleMatchRankInfo;

// The backdrop. WifiBattleMatchResource_Create takes the unit of the cell actors and a kind of backdrop, 0 to 3
WifiBattleMatchResource *WifiBattleMatchResource_Create(CellActorUnit *unit, u32 kind, HeapID heapId);
void WifiBattleMatchResource_Free(WifiBattleMatchResource *res);
// Loads the BG screens of a kind of backdrop
void WifiBattleMatchResource_LoadBG(WifiBattleMatchResource *res, u32 kind, HeapID heapId);
// Animates the backdrop's palette
void WifiBattleMatchResource_Update(WifiBattleMatchResource *res);

// The rank card
WifiBattleMatchCard *WifiBattleMatchRankCard_Create(const WifiBattleMatchRankInfo *info, u32 titleMessage,
                                                    PlayerInfo *playerInfo, CellActorUnit *unit,
                                                    WifiBattleMatchResource *res, Font *font, PrintQueue *printQueue,
                                                    MessageData *messageData, WordSet *wordSet, HeapID heapId);
void WifiBattleMatchRankCard_Free(WifiBattleMatchCard *card);

// The digital card. The first of each pair is for the Wi-Fi competition's, the second for the live one's. ratio says
// whether the card's results are printed as two numbers with a message between them; main picks the main screen, or the
// sub screen
WifiBattleMatchCard *WifiBattleMatchWifiCard_Create(const WifiBattleMatchWifiCardInfo *info, u32 ratio,
                                                    PlayerInfo *playerInfo, CellActorUnit *unit,
                                                    WifiBattleMatchResource *res, Font *font, PrintQueue *printQueue,
                                                    MessageData *messageData, WordSet *wordSet, TournamentTeam *records,
                                                    BOOL main, HeapID heapId);
WifiBattleMatchCard *WifiBattleMatchLiveCard_Create(const WifiBattleMatchLiveCardInfo *info, PlayerInfo *playerInfo,
                                                    CellActorUnit *unit, WifiBattleMatchResource *res, Font *font,
                                                    PrintQueue *printQueue, MessageData *messageData, WordSet *wordSet,
                                                    TournamentTeam *records, BOOL main, HeapID heapId);
void WifiBattleMatchWifiCard_Free(WifiBattleMatchCard *card);
void WifiBattleMatchLiveCard_Free(WifiBattleMatchCard *card);
// Shows a page of the card: its Pokémon, then two other pages that hide them
void WifiBattleMatchWifiCard_ShowPage(WifiBattleMatchCard *card, u32 page, MessageData *messageData,
                                      PrintQueue *printQueue, Font *font, HeapID heapId);
void WifiBattleMatchLiveCard_ShowPage(WifiBattleMatchCard *card, u32 page, MessageData *messageData,
                                      PrintQueue *printQueue, Font *font, HeapID heapId);
// Is TRUE once everything of the card is printed
BOOL WifiBattleMatchCard_Flush(WifiBattleMatchCard *card, PrintQueue *printQueue);
// Slide the card in and out, each frame, and return TRUE once it is done
BOOL WifiBattleMatchCard_SlideIn(WifiBattleMatchCard *card);
BOOL WifiBattleMatchCard_SlideOut(WifiBattleMatchCard *card);

// The other player's card
WifiBattleMatchPartnerCard *WifiBattleMatchPartnerCard_Create(const WifiBattleMatchPlayer *data, CellActorUnit *unit,
                                                              WifiBattleMatchResource *res, Font *font,
                                                              PrintQueue *printQueue, MessageData *messageData,
                                                              WordSet *wordSet, u32 kind, u32 shown, u32 variant,
                                                              HeapID heapId);
void WifiBattleMatchPartnerCard_Free(WifiBattleMatchPartnerCard *card);
BOOL WifiBattleMatchPartnerCard_Flush(WifiBattleMatchPartnerCard *card, PrintQueue *printQueue);
BOOL WifiBattleMatchPartnerCard_SlideIn(WifiBattleMatchPartnerCard *card);

// The icon of the link
WifiBattleMatchLinkIcon *WifiBattleMatchLinkIcon_Create(CellActorUnit *unit, WifiBattleMatchResource *res,
                                                        HeapID heapId);
void WifiBattleMatchLinkIcon_Free(WifiBattleMatchLinkIcon *icon);
void WifiBattleMatchLinkIcon_Update(WifiBattleMatchLinkIcon *icon);
void WifiBattleMatchLinkIcon_SetShown(WifiBattleMatchLinkIcon *icon, BOOL shown);

// The list of the team
WifiBattleMatchTeamList *WifiBattleMatchTeamList_Create(BattleBoxSave *battleBox, CellActorUnit *unit,
                                                        WifiBattleMatchResource *res, Font *font,
                                                        PrintQueue *printQueue, MessageData *messageData,
                                                        HeapID heapId);
void WifiBattleMatchTeamList_Free(WifiBattleMatchTeamList *list);
BOOL WifiBattleMatchTeamList_SlideIn(WifiBattleMatchTeamList *list);
BOOL WifiBattleMatchTeamList_SlideOut(WifiBattleMatchTeamList *list);
BOOL WifiBattleMatchTeamList_Flush(WifiBattleMatchTeamList *list, PrintQueue *printQueue);

#endif // POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_VIEW_H
