#include "asm/field_script.inc"
#include "text/script/route_14.h"

    ScriptEntry Route14_Sign_Route14
    ScriptEntry Route14_Sign_TrainerTipsMaximum
    ScriptEntry Route14_Sign_TrainerTipsWhileUsing
    ScriptEntriesEnd

Route14_Sign_Route14:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 14"
    MessagePlaceSign Route14_Text_Route14, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route14_Sign_TrainerTipsMaximum:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips!\n[f000]븁\u0000\nThe maximum number of Boxes is now 24![f000]븁\u0000\nIn other words, you can store\n720 Pokémon!"
    MessagePlaceSign Route14_Text_TrainerTipsMaximumNumber, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_14_MAXIMUM
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route14_Sign_TrainerTipsWhileUsing:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips!\n[f000]븁\u0000\nWhile you are using the Xtransceiver,\npress a direction on the +Control Pad.[f000]븁\u0000\nThe appearance of the screen will\nchange in varied ways!"
    MessagePlaceSign Route14_Text_TrainerTipsWhileUsing, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_14_WHILE_USING
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
