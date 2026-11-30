#include "asm/field_script.inc"
#include "text/script/route_9.h"

    ScriptEntry Route9_Sign_Route9
    ScriptEntry Route9_Sign_ShoppingMall
    ScriptEntry Route9_Sign_TrainerTips
    ScriptEntry Route9_Sign_TubelineBridge
    ScriptEntriesEnd

Route9_Sign_Route9:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 9"
    MessagePlaceSign Route9_Text_Route9, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route9_Sign_ShoppingMall:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Shopping Mall Nine\nColorful and wonderful!"
    MessagePlaceSign Route9_Text_ShoppingMallNineColorful, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route9_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips!\n[f000]븁\u0000\nOne kind of Pokémon\ncan have different Abilities.[f000]븁\u0000\nTry to catch Pokémon you've\nalready caught before!"
    MessagePlaceSign Route9_Text_TrainerTipsOneKind, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_9
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route9_Sign_TubelineBridge:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Tubeline Bridge\nUnova's famous railway bridge"
    MessagePlaceSign Route9_Text_TubelineBridgeUnovasFamous, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
