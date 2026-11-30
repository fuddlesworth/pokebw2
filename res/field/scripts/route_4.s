#include "asm/field_script.inc"
#include "text/script/route_4.h"

    ScriptEntry Route4_Sign_TrainerTips
    ScriptEntry Route4_Sign_PlannedRoute
    ScriptEntry Route4_Sign_Route4
    ScriptEntry Route4_Npc_Boulder
    ScriptEntry Route4_Trigger_ColressBattle
    ScriptEntry Route4_Npc_BoulderWorker
    ScriptEntry Route4_Npc_TeamPlasmaTalk
    ScriptEntry Route4_Npc_Mandibuzz
    ScriptEntry Route4_Init_WeekdayFlags
    ScriptEntry Route4_Npc_RuinsWoman
    ScriptEntry Route4_Npc_Hiker
    ScriptEntry Route4_Npc_RelicCastleBacker
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

Route4_Init_WeekdayFlags:
    RTCGetWeekDay 0x8023
    VMStackPush 0x8023
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_DAILY_0x0ad6
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_007B
    FlagReset EVENT_FLAG_0x0386
    VMJump L_007F

L_007B:
    FlagSet EVENT_FLAG_0x0386

L_007F:
    VMStackPush EVENT_WORK_0x4111
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_0x0960
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00AE
    HollowRivalSetValue 2, 14
    VMJump L_00D7

L_00AE:
    VMStackPush EVENT_WORK_0x4111
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMStackPushFlag EVENT_FLAG_0x0960
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00D7
    HollowRivalSetValue 2, 0

L_00D7:
    VMHalt

Route4_Trigger_ColressBattle:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    PlayerGetDirection 0x8020
    VMStackPush 0x8021
    VMStackPushConst 432
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0139
    ActorCommandExec 15, Movement_04A0
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_011F
    VMSleep 20
    ActorCommandExec 255, Movement_06B8

L_011F:
    ActorCommandWait
    ActorCommandExec 15, Movement_04AC
    ActorCommandExec 255, Movement_04D0
    ActorCommandWait
    VMJump L_01F9

L_0139:
    VMStackPush 0x8021
    VMStackPushConst 430
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_017C
    ActorWalkRoute 15, 431, 583, 0, 8, 0
    ActorCommandExec 255, Movement_0680
    ActorCommandWait
    ActorCommandExec 15, Movement_06C8
    ActorCommandExec 255, Movement_06D0
    ActorCommandWait
    VMJump L_01F9

L_017C:
    VMStackPush 0x8021
    VMStackPushConst 431
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01B1
    ActorCommandExec 15, Movement_04B4
    ActorCommandWait
    ActorCommandExec 15, Movement_06C8
    ActorCommandExec 255, Movement_04C0
    ActorCommandWait
    VMJump L_01F9

L_01B1:
    WorkSub 0x8022, 1
    ActorWalkRoute 15, 0x8021, 0x8022, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 15, Movement_06C0
    ActorCommandWait
    ActorWalkRoute 15, 431, 583, 4, 8, 0
    ActorWalkRoute 255, 430, 583, 4, 8, 1
    ActorCommandWait
    ActorCommandExec 15, Movement_06C8
    ActorCommandWait

L_01F9:
    // "Colress: I've been waiting for you![f000]븁\u0000\nWhat's the matter?\nInterested in what's behind me?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route4_Text_ColressIveBeenWaiting, 15, 0, 0
    // "These are not mere rocks, but\nthe Pokémon known as Crustle.[f000]븁\u0000\nObserve.[f000]븁\u0000\nWith this device I created\nto energize Pokémon, I'll...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route4_Text_TheseNotMereRocks, 15, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 15, Movement_06B8
    VMSleep 4
    ActorCommandExec 255, Movement_06B8
    ActorCommandWait
    SEPlay SEQ_SE_SHINKA_W025
    ActorCommandExec 15, Movement_04E0
    ActorCommandWait
    SEWait
    ActorCommandExec 12, Movement_04F4
    ActorCommandExec 14, Movement_04E8
    ActorCommandExec 17, Movement_06C0
    VMSleep 4
    ActorCommandExec 23, Movement_04E8
    ActorCommandExec 13, Movement_04E8
    ActorCommandExec 18, Movement_06C0
    ActorCommandWait
    ActorCommandExec 19, Movement_04E8
    ActorCommandExec 21, Movement_06C0
    VMSleep 4
    ActorCommandExec 20, Movement_06C0
    ActorCommandExec 22, Movement_06C0
    ActorCommandExec 24, Movement_04F4
    ActorCommandWait
    FadeEx 3, 0, 16, 4
    ActorCommandExec 21, Movement_0508
    ActorCommandExec 22, Movement_0508
    VMSleep 4
    ActorCommandExec 19, Movement_0500
    ActorCommandExec 24, Movement_0508
    ActorCommandExec 12, Movement_0500
    ActorCommandExec 13, Movement_0500
    VMSleep 4
    ActorCommandExec 18, Movement_0500
    ActorCommandWait
    FadeExWait
    ActorDelete 12
    ActorDelete 13
    ActorDelete 14
    ActorDelete 17
    ActorDelete 18
    ActorDelete 19
    ActorDelete 20
    ActorDelete 21
    ActorDelete 22
    ActorDelete 23
    ActorDelete 24
    FadeEx 3, 16, 0, 4
    FadeExWait
    // "Colress: Those Crustle...[f000]븁\u0000\nWere they just lying here,\nout of energy, with their[f000]븀\u0000\nboulders on their backs?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route4_Text_ColressThoseCrustleWere, 15, 0, 0
    MessageWindowCloseAll
    BGMPlay SEQ_BGM_E_ACHROMA
    ActorCommandExec 15, Movement_06C8
    VMSleep 4
    ActorCommandExec 255, Movement_06D0
    ActorCommandWait
    // "Team Plasma said we should recognize\nthe potential in Pokémon and[f000]븀\u0000\nliberate them from humans.[f000]븁\u0000\nI disagree.[f000]븁\u0000\nConversely, it should be humans who bring\nout the hidden potential in Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route4_Text_TeamPlasmaSaidWe, 15, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 15, Movement_04E0
    ActorCommandWait
    WordSetPlayerName 0
    // "Now that I think of it,\nI never asked your name.[f000]븁\u0000\n...\n...[f000]븁\u0000\n[f000]Ā\u0001\u0000...\nI'll remember that name.[f000]븁\u0000\nWell then, I will test you to see if\nyou're a Trainer who can bring out[f000]븀\u0000\nthe hidden potential of Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route4_Text_NowThinkNeverAsked, 15, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_COLRESS, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_039B
    CallTrainerBattleEnd
    VMJump L_039D

L_039B:
    CallTrainerLose

L_039D:
    WordSetPlayerName 0
    // "Colress: I see! Just like the\nGym Leaders in each area or the[f000]븀\u0000\nElite Four and Champion in the[f000]븀\u0000\nPokémon League, you bring out the[f000]븀\u0000\npower in Pokémon by being kind to them![f000]븁\u0000\nThat's the kind of person you are.[f000]븁\u0000\nI'm extremely grateful for your help.\nThis is a token of my gratitude.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route4_Text_ColressSeeJustLike, 15, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 46
    WorkSet 0x8001, 1
    RTCallGlobal 2805
    VMStackPop 0x8001
    VMStackPop 0x8000
    WordSetPlayerName 0
    // "Colress: It's so frustrating![f000]븁\u0000\nIf only we could talk to Pokémon\nin order to bring out their power![f000]븁\u0000\nBut there's no way a person\nlike that could ever exist![f000]븁\u0000\nWell then, [f000]Ā\u0001\u0000,\nI hope to see you again sometime.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route4_Text_ColressItsFrustratingIf, 15, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorWalkRoute 15, 431, 572, 4, 8, 0
    VMSleep 8
    ActorCommandExec 255, Movement_06B8
    ActorCommandWait
    ActorDelete 15
    BGMChangeMap
    WorkSetConst EVENT_WORK_0x40b6, 3
    FlagSet EVENT_FLAG_0x02f6
    FlagSet EVENT_FLAG_0x02f5
    FlagReset EVENT_FLAG_0x03dc
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_Npc_BoulderWorker:
    ActorsPauseAll
    VMStackPush EVENT_WORK_0x40b6
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_044E
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I never would have guessed\nthey were Crustle...[f000]븁\u0000\nIf you're interested in Crustle,\nyou'll find them in the Desert Resort,[f000]븀\u0000\nwhich is just past here!"
    ParentActorMessage MSGFILE_SCRIPT, Route4_Text_NeverWouldHaveGuessed, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0462

L_044E:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hey, Trainer![f000]븁\u0000\nThese boulders suddenly\nlined up like this...[f000]븁\u0000\nWhat's more, the HM Strength\nwon't budge them."
    ParentActorMessage MSGFILE_SCRIPT, Route4_Text_HeyTrainerTheseBoulders, 0, 0
    LastKeyWait
    ActorMessageClose

L_0462:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_Npc_TeamPlasmaTalk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Team Plasma said we should recognize\nthe potential in Pokémon and[f000]븀\u0000\nliberate them from humans.[f000]븁\u0000\nI disagree.[f000]븁\u0000\nConversely, it should be humans who bring\nout the hidden potential in Pokémon![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, Route4_Text_TeamPlasmaSaidWe, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_Npc_Boulder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    // "It's a big boulder, but it doesn't\nlook like a Pokémon can move it..."
    SystemMessage Route4_Text_ItsBigBoulderBut, 2
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Movement_04A0:
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Movement_04AC:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

Movement_04B4:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Movement_04C0:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Movement_04D0:
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Movement_04E0:
    Move MOVEMENT_ANIM_WAIT_END_INIT10_SE, 1
    MoveEnd

Movement_04E8:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

Movement_04F4:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

Movement_0500:
    Move MOVEMENT_WALK_UP_8F, 8
    MoveEnd

Movement_0508:
    Move MOVEMENT_WALK_UP_8F, 7
    MoveEnd
    VMStackAdd
    DebugPrint 254
    VMNop

Route4_Npc_RuinsWoman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Places with ruins are being\ndeveloped one after another.[f000]븁\u0000\nWe end up losing parts of our history..."
    ParentActorMessage MSGFILE_SCRIPT, Route4_Text_PlacesRuinsBeingDeveloped, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_Npc_Hiker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh! Trainer, when you see sand...[f000]븁\u0000\nDo you notice how some areas are lighter?\nAnd some of the sand looks...darker...[f000]븁\u0000\nPokémon are hiding in the darker sand!"
    ParentActorMessage MSGFILE_SCRIPT, Route4_Text_OhTrainerWhenSee, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_Npc_RelicCastleBacker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Relic Castle is being buried in sand...\nSomeday, memories of it may be[f000]븀\u0000\nburied, too."
    ParentActorMessage MSGFILE_SCRIPT, Route4_Text_RelicCastleBeingBuried, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nPokémon have a source of energy\nfor using moves.[f000]븁\u0000\nIt's called PP, meaning Power Points.\nThey have PP for each move.[f000]븁\u0000\nWhen a move has no PP remaining,\nthat Pokémon cannot use that move.[f000]븁\u0000\nThat's a good time to head for\nthe Pokémon Center!"
    MessagePlaceSign Route4_Text_TrainerTipsPokemonHave, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_0x0a6b
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_Sign_PlannedRoute:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 4\nPlanned route-expansion area"
    MessagePlaceSign Route4_Text_Route4PlannedRoute, 2
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_Sign_Route4:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 4"
    MessagePlaceSign Route4_Text_Route4, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route4_Npc_Mandibuzz:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    PVPlay 630, 0
    // "Awwwwk!"
    ScreamMessage Route4_Text_Awwwwk, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8024, 128
    WorkOr 0x8024, 8
    CallWildBattle 630, 25, 0x8024
    WorkSetConst 0x8024, 0
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0620
    FlagSet EVENT_FLAG_0x0386
    FlagSet EVENT_FLAG_DAILY_0x0ad6
    ActorDelete 25
    CallWildBattleEnd
    VMJump L_0622

L_0620:
    CallWildLose

L_0622:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0639
    VMJump L_063F

L_0639:
    VMJump L_066F

L_063F:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_065F
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_065F
    VMJump L_066F

L_065F:
    // "Mandibuzz flew off into the sky..."
    SystemMessage Route4_Text_MandibuzzFlewOffInto, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_066F

L_066F:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

Movement_0680:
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

Movement_06B8:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Movement_06C0:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Movement_06C8:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Movement_06D0:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
