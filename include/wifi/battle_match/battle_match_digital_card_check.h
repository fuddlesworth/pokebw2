#ifndef POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_DIGITAL_CARD_CHECK_H
#define POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_DIGITAL_CARD_CHECK_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "wifi/battle_match/battle_match_graphic.h"
#include "wifi/battle_match/battle_match_util.h"
#include "wifi/battle_match/battle_match_view.h"

// Overlay 261's digitalcardcheck.c (named by its embedded string): the screen of the battle competitions' digital
// player card, which the player checks and can unregister from the competition. Swan has none of these; the names are
// ours

typedef struct DigitalCardCheck DigitalCardCheck;

// Which competition's card
enum {
    DIGITAL_CARD_CHECK_WIFI,
    DIGITAL_CARD_CHECK_LIVE,
};

typedef struct {
    // A DIGITAL_CARD_CHECK_*
    u32 mode;
    WifiBattleMatchMessageBox *messageBox;
    Font *font;
    // The Entree Forest's messages
    MessageData *messageData;
    PrintQueue *printQueue;
    WifiBattleMatchResource *seq;
    WifiBattleMatchGraphic *net;
    GameData *gameData;
} DigitalCardCheckParam;

DigitalCardCheck *DigitalCardCheck_Create(const DigitalCardCheckParam *param, HeapID heapId);
void DigitalCardCheck_Delete(DigitalCardCheck *check);
// Called every frame
void DigitalCardCheck_Update(DigitalCardCheck *check);
BOOL DigitalCardCheck_IsFinished(DigitalCardCheck *check);

#endif // POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_DIGITAL_CARD_CHECK_H
