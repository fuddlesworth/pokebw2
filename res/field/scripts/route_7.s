#include "asm/field_script.inc"
#include "text/script/route_7.h"

    ScriptEntry Route7_Sign_Route7
    ScriptEntry Route7_Sign_CelestialTower
    ScriptEntry Route7_Sign_TrainerTips
    ScriptEntry Route7_Init_Reset
    ScriptEntry Route7_Trigger_Xtransceiver
    ScriptEntry Route7_Npc_BattleGirl
    ScriptEntriesEnd

Route7_Init_Reset:
    FlagReset EVENT_FLAG_CELESTIAL_TOWER_BELL_RUNG
    VMHalt

Route7_Sign_Route7:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 7"
    MessagePlaceSign Route7_Text_Route7, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route7_Sign_CelestialTower:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Celestial Tower\nA place of rest for innocent spirits"
    MessagePlaceSign Route7_Text_CelestialTowerPlaceRest, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route7_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nThe number of Exp. Points you get\nafter a battle is based on levels.[f000]븁\u0000\nWhen your Pokémon is weaker than\nits opponent, it will get more.[f000]븁\u0000\nBut if your Pokémon is stronger,\nit won't get as many."
    MessagePlaceSign Route7_Text_TrainerTipsNumberExp, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route7_Npc_BattleGirl:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "If you stand still on the raised walkway,\nyou'll fall off!"
    ParentActorMessage MSGFILE_SCRIPT, Route7_Text_IfStandStillRaised, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route7_Trigger_Xtransceiver:
    ActorsPauseAll
    MEPlay SEQ_ME_CALL
    // "The Xtransceiver is ringing."
    SystemMessage Route7_Text_XtransceiverRinging, 2
    MEWait
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 picked up the Xtransceiver.[f000]븁\u0000"
    SystemMessage Route7_Text_PickedUpXtransceiver, 2
    MessageWindowCloseAll
    FadeOutBlackQ
    FadeWait
    CallXTransceiver 4, 0
    FadeInBlackQ
    FadeWait
    WorkSetConst EVENT_WORK_ROUTE_7_XTRANSCEIVER_SCENE_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
