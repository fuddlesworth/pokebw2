#include "asm/field_script.inc"
#include "text/script/route_4_16.h"

    ScriptEntry Route4_16_Init_WeekdayFlags
    ScriptEntry Route4_16_Trigger_ColressBattle
    ScriptEntry Route4_16_Npc_BoulderWorker
    ScriptEntry Route4_16_Npc_TeamPlasmaTalk
    ScriptEntry Route4_16_Npc_Boulder
    ScriptEntry Route4_16_Sign_Route4
    ScriptEntry Route4_16_Event_TrainerTipsSign
    ScriptEntry Route4_16_Sign_DesertResort
    ScriptEntry Route4_16_Sign_TrainerTips
    ScriptEntry Route4_16_Npc_Braviary
    ScriptEntry Route4_16_Npc_Woman
    ScriptEntry Route4_16_Npc_Hiker
    ScriptEntry Route4_16_Npc_RuinsBacker
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

Route4_16_Init_WeekdayFlags:
    RTCGetWeekDay 0x8023
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_DAILY_ROUTE_4_WEEKDAY_POKEMON
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_007F
    FlagReset EVENT_FLAG_ROUTE_4_HIDE_MANDIBUZZ_BRAVIARY
    VMJump L_0083

L_007F:
    FlagSet EVENT_FLAG_ROUTE_4_HIDE_MANDIBUZZ_BRAVIARY

L_0083:
    VMStackPush EVENT_WORK_PINWHEEL_FOREST_2_GORM_CHEREN_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00B2
    HollowRivalSetValue 2, 14
    VMJump L_00DB

L_00B2:
    VMStackPush EVENT_WORK_PINWHEEL_FOREST_2_GORM_CHEREN_STATE
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00DB
    HollowRivalSetValue 2, 0

L_00DB:
    VMHalt

Route4_16_Trigger_ColressBattle:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    PlayerGetDirection 0x8020
    VMStackPush 0x8021
    VMStackPushConst 407
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_011E
    ActorCommandExec 14, Route4_16_Movement_ColressBattle_Npc14_1
    ActorCommandWait
    ActorCommandExec 14, Route4_16_Movement_ColressBattle_Npc14_2
    ActorCommandExec 255, Route4_16_Movement_ColressBattle_Player_1
    ActorCommandWait
    VMJump L_01DE

L_011E:
    VMStackPush 0x8021
    VMStackPushConst 405
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0161
    ActorWalkRoute 14, 406, 577, 0, 8, 0
    ActorCommandExec 255, Route4_16_Movement_ColressBattle_Player_2
    ActorCommandWait
    ActorCommandExec 14, Route4_16_Movement_ColressBattle_Npc14_3
    ActorCommandExec 255, Route4_16_Movement_ColressBattle_Player_3
    ActorCommandWait
    VMJump L_01DE

L_0161:
    VMStackPush 0x8021
    VMStackPushConst 406
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0196
    ActorCommandExec 14, Route4_16_Movement_ColressBattle_Npc14_4
    ActorCommandWait
    ActorCommandExec 14, Route4_16_Movement_ColressBattle_Npc14_3
    ActorCommandExec 255, Route4_16_Movement_ColressBattle_Player_4
    ActorCommandWait
    VMJump L_01DE

L_0196:
    WorkSub 0x8022, 1
    ActorWalkRoute 14, 0x8021, 0x8022, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 14, Route4_16_Movement_ColressBattle_Npc14_5
    ActorCommandWait
    ActorWalkRoute 14, 406, 577, 4, 8, 0
    ActorWalkRoute 255, 405, 577, 4, 8, 1
    ActorCommandWait
    ActorCommandExec 14, Route4_16_Movement_ColressBattle_Npc14_3
    ActorCommandWait

L_01DE:
    // "Colress: I've been waiting for you![f000]븁\u0000\nWhat's the matter?\nInterested in what's behind me?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route416_Text_ColressIveBeenWaiting, 14, 0, 0
    // "These are not mere rocks, but\nthe Pokémon known as Crustle.[f000]븁\u0000\nObserve.[f000]븁\u0000\nWith this device I created\nto energize Pokémon, I'll...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route416_Text_TheseNotMereRocks, 14, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 14, Route4_16_Movement_ColressBattle_Npc14_6
    VMSleep 4
    ActorCommandExec 255, Route4_16_Movement_ColressBattle_Npc14_6
    ActorCommandWait
    SEPlay SEQ_SE_SHINKA_W025
    ActorCommandExec 14, Route4_16_Movement_ColressBattle_Npc14_7
    ActorCommandWait
    SEWait
    ActorCommandExec 15, Route4_16_Movement_ColressBattle_Npc15
    ActorCommandExec 17, Route4_16_Movement_ColressBattle_Npc17
    ActorCommandExec 18, Route4_16_Movement_ColressBattle_Npc14_5
    VMSleep 4
    ActorCommandExec 16, Route4_16_Movement_ColressBattle_Npc17
    ActorCommandExec 19, Route4_16_Movement_ColressBattle_Npc14_5
    VMSleep 4
    ActorCommandExec 21, Route4_16_Movement_ColressBattle_Npc17
    ActorCommandExec 20, Route4_16_Movement_ColressBattle_Npc14_5
    VMSleep 4
    ActorCommandExec 22, Route4_16_Movement_ColressBattle_Npc14_5
    ActorCommandWait
    ActorCommandExec 20, Route4_16_Movement_ColressBattle_Npc20
    VMSleep 4
    ActorCommandExec 21, Route4_16_Movement_ColressBattle_Npc21
    ActorCommandExec 15, Route4_16_Movement_ColressBattle_Npc21
    ActorCommandExec 16, Route4_16_Movement_ColressBattle_Npc21
    VMSleep 4
    ActorCommandExec 19, Route4_16_Movement_ColressBattle_Npc21
    VMSleep 4
    ActorCommandExec 17, Route4_16_Movement_ColressBattle_Npc21
    VMSleep 4
    ActorCommandExec 18, Route4_16_Movement_ColressBattle_Npc21
    ActorCommandExec 22, Route4_16_Movement_ColressBattle_Npc21
    ActorCommandWait
    // "Colress: Those Crustle...[f000]븁\u0000\nWere they just lying here,\nout of energy, with their[f000]븀\u0000\nboulders on their backs?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route416_Text_ColressThoseCrustleWere, 14, 0, 0
    MessageWindowCloseAll
    BGMPlay SEQ_BGM_E_ACHROMA
    ActorCommandExec 14, Route4_16_Movement_ColressBattle_Npc14_3
    VMSleep 4
    ActorCommandExec 255, Route4_16_Movement_ColressBattle_Player_3
    ActorCommandWait
    // "Team Plasma said we should recognize\nthe potential in Pokémon and[f000]븀\u0000\nliberate them from humans.[f000]븁\u0000\nI disagree.[f000]븁\u0000\nConversely, it should be humans who bring\nout the hidden potential in Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route416_Text_TeamPlasmaSaidWe, 14, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 14, Route4_16_Movement_ColressBattle_Npc14_7
    ActorCommandWait
    WordSetPlayerName 0
    // "Now that I think of it,\nI never asked your name.[f000]븁\u0000\n...\n...[f000]븁\u0000\n[f000]Ā\u0001\u0000...\nI'll remember that name.[f000]븁\u0000\nWell then, I will test you to see if\nyou're a Trainer who can bring out[f000]븀\u0000\nthe hidden potential of Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route416_Text_NowThinkNeverAsked, 14, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_COLRESS, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0336
    CallTrainerBattleEnd
    VMJump L_0338

L_0336:
    CallTrainerLose

L_0338:
    WordSetPlayerName 0
    // "Colress: I see! Just like the\nGym Leaders in each area or the[f000]븀\u0000\nElite Four and Champion in the[f000]븀\u0000\nPokémon League, you bring out the[f000]븀\u0000\npower in Pokémon by being kind to them![f000]븁\u0000\nThat's the kind of person you are.[f000]븁\u0000\nI'm extremely grateful for your help.\nThis is a token of my gratitude.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route416_Text_ColressSeeJustLike, 14, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 46
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    WordSetPlayerName 0
    // "Colress: It's so frustrating![f000]븁\u0000\nIf only we could talk to Pokémon\nin order to bring out their power![f000]븁\u0000\nBut there's no way a person\nlike that could ever exist![f000]븁\u0000\nWell then, [f000]Ā\u0001\u0000,\nI hope to see you again sometime.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route416_Text_ColressItsFrustratingIf, 14, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorWalkRoute 14, 406, 563, 4, 8, 0
    VMSleep 8
    ActorCommandExec 255, Route4_16_Movement_ColressBattle_Npc14_6
    ActorCommandWait
    BGMChangeMap
    ActorDelete 14
    ActorDelete 15
    ActorDelete 16
    ActorDelete 17
    ActorDelete 18
    ActorDelete 19
    ActorDelete 21
    ActorDelete 22
    ActorDelete 20
    WorkSetConst EVENT_WORK_ROUTE_4_COLRESS_STATE, 3
    FlagSet EVENT_FLAG_ROUTE_4_HIDE_TEAM_PLASMA_TALKERS
    FlagSet EVENT_FLAG_ROUTE_4_HIDE_BOULDERS
    FlagReset EVENT_FLAG_ROUTE_4_HIDE_BOULDER_WORKERS
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Route4_16_Movement_ColressBattle_Npc14_1:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Npc14_2:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Npc14_4:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Player_4:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Player_1:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Npc14_7:
    Move MOVEMENT_ANIM_WAIT_END_INIT10_SE, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Npc17:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Npc15:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Npc21:
    Move MOVEMENT_WALK_UP_8F, 12
    MoveEnd

Route4_16_Movement_ColressBattle_Npc20:
    Move MOVEMENT_WALK_UP_8F, 11
    MoveEnd

Route4_16_Npc_BoulderWorker:
    ActorsPauseAll
    VMStackPush EVENT_WORK_ROUTE_4_COLRESS_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_047B
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I never would have guessed\nthey were Crustle...[f000]븁\u0000\nIf you're interested in Crustle,\nyou'll find them in the Desert Resort,[f000]븀\u0000\nwhich is just past here!"
    ParentActorMessage MSGFILE_SCRIPT, Route416_Text_NeverWouldHaveGuessed, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_048F

L_047B:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey, Trainer![f000]븁\u0000\nThese boulders suddenly\nlined up like this...[f000]븁\u0000\nWhat's more, the HM Strength\nwon't budge them."
    ParentActorMessage MSGFILE_SCRIPT, Route416_Text_HeyTrainerTheseBoulders, 0, 0
    LastKeyWait
    ActorMessageClose

L_048F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_16_Npc_TeamPlasmaTalk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma said we should recognize\nthe potential in Pokémon and[f000]븀\u0000\nliberate them from humans.[f000]븁\u0000\nI disagree.[f000]븁\u0000\nConversely, it should be humans who bring\nout the hidden potential in Pokémon![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route416_Text_TeamPlasmaSaidWe, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_16_Npc_Boulder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    // "It's a big boulder, but it doesn't\nlook like a Pokémon can move it..."
    SystemMessage Route416_Text_ItsBigBoulderBut, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_16_Npc_Woman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "All I do is look at the cars\ndriving down the freeway."
    ParentActorMessage MSGFILE_SCRIPT, Route416_Text_AllLookCarsDriving, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_16_Npc_Hiker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh! Trainer, take a look at the sand.[f000]븁\u0000\nDo you see how some areas are lighter?\nAnd some of the sand looks...darker...[f000]븁\u0000\nPokémon are hiding in the darker sand!"
    ParentActorMessage MSGFILE_SCRIPT, Route416_Text_OhTrainerTakeLook, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_16_Npc_RuinsBacker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "When the ruins were discovered,\nnew construction was stopped...[f000]븁\u0000\nGuess you can't compete\nagainst the weight of history."
    ParentActorMessage MSGFILE_SCRIPT, Route416_Text_WhenRuinsWereDiscovered, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_16_Sign_Route4:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 4"
    MessagePlaceSign Route416_Text_Route4, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_16_Event_TrainerTipsSign:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nPokémon have a source of energy\nfor using moves.[f000]븁\u0000\nIt's called PP, meaning Power Points.\nThey have PP for each move.[f000]븁\u0000\nWhen a move has no PP remaining,\nthat Pokémon cannot use that move.[f000]븁\u0000\nThat's a good time to head for\nthe Pokémon Center!"
    MessagePlaceSign Route416_Text_TrainerTipsPokemonHave, 0
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_16_Sign_DesertResort:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Desert Resort Ahead\nRight: Nimbasa City"
    MessagePlaceSign Route416_Text_DesertResortAheadRight, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_16_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nPokémon have a source of energy\nfor using moves.[f000]븁\u0000\nIt's called PP, meaning Power Points.\nThey have PP for each move.[f000]븁\u0000\nWhen a move has no PP remaining,\nthat Pokémon cannot use that move.[f000]븁\u0000\nThat's a good time to head for\nthe Pokémon Center!"
    MessagePlaceSign Route416_Text_TrainerTipsPokemonHave, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_4
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_16_Npc_Braviary:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    PVPlay 628, 0
    // "Ra ra ra ra!"
    ScreamMessage Route416_Text_RaRaRaRa, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8024, 128
    WorkOr 0x8024, 8
    CallWildBattle 628, 25, 0x8024
    WorkSetConst 0x8024, 0
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_05EC
    FlagSet EVENT_FLAG_ROUTE_4_HIDE_MANDIBUZZ_BRAVIARY
    FlagSet EVENT_FLAG_DAILY_ROUTE_4_WEEKDAY_POKEMON
    ActorDelete 12
    CallWildBattleEnd
    VMJump L_05EE

L_05EC:
    CallWildLose

L_05EE:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0605
    VMJump L_060B

L_0605:
    VMJump L_063B

L_060B:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_062B
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_062B
    VMJump L_063B

L_062B:
    // "Braviary flew off into the sky..."
    SystemMessage Route416_Text_BraviaryFlewOffInto, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_063B

L_063B:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Player_2:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Npc14_6:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Npc14_5:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Npc14_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route4_16_Movement_ColressBattle_Player_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
