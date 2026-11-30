#include "asm/field_script.inc"
#include "text/script/route_12.h"

    ScriptEntry Route12_Sign_Route12
    ScriptEntry Route12_Sign_TrainerTips
    ScriptEntry Route12_Sign_Route12Second
    ScriptEntriesEnd

Route12_Sign_Route12:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 12"
    MessagePlaceSign Route12_Text_Route12, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route12_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips!\n[f000]븁\u0000\nTry pressing SELECT while\norganizing your PC Box.[f000]븁\u0000\nIt'll let you move your Pokémon\naround more easily![f000]븁\u0000\nThe more Pokémon you deposit,\nthe more Boxes you'll have."
    MessagePlaceSign Route12_Text_TrainerTipsTryPressing, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_12
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route12_Sign_Route12Second:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 12"
    MessagePlaceSign Route12_Text_Route12_2, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
