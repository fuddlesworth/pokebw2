#include "asm/field_script.inc"
#include "text/script/reversal_mountain_10.h"

    ScriptEntry ReversalMountain10_Init_ResetFlag
    ScriptEntry ReversalMountain10_Init_Empty
    ScriptEntry ReversalMountain10_Init_BiancaMeeting
    ScriptEntry ReversalMountain10_Trigger_BiancaLeave
    ScriptEntry ReversalMountain10_Trigger_BiancaHere
    ScriptEntry ReversalMountain10_Npc_Model249
    ScriptEntry ReversalMountain10_Npc_ScientistHabitat
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

ReversalMountain10_Init_ResetFlag:
    VMStackPush EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_LEAVE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_005D
    WorkSetConst EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_LEAVE_STATE, 1
    FlagReset EVENT_FLAG_REVERSAL_MOUNTAIN_HIDE_BIANCA_MEETING

L_005D:
    VMHalt

ReversalMountain10_Init_Empty:
    VMHalt

ReversalMountain10_Init_BiancaMeeting:
    ActorsPauseAll
    WordSetPlayerName 0
    VMStackPushFlag EVENT_FLAG_REVERSAL_MOUNTAIN_SEEN_BIANCA_MEETING
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_013C
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0094
    PlayerSetSpecialSequence 1

L_0094:
    ActorCommandExec 13, ReversalMountain10_Movement_BiancaMeeting_Npc13_1
    ActorCommandWait
    // "Bianca: Heeey! [f000]Ā\u0001\u0000![f000]븁\u0000"
    // "Bianca: Hi there, [f000]Ā\u0001\u0000![f000]븁\u0000"
    ActorMessageGendered 1024, ReversalMountain10_Text_BiancaHeeey, ReversalMountain10_Text_BiancaHiThere, 13, 0, 0
    // "Um, you know what?[f000]븁\u0000\nThere's something I want to investigate\nhere in Reversal Mountain.[f000]븁\u0000\nBut the wild Pokémon here are really\ntough, and I'm having trouble with them![f000]븁\u0000\nCould you come with me? Please?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_UmKnowWhatTheres, 13, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 13, ReversalMountain10_Movement_BiancaMeeting_Npc13_2
    ActorCommandWait
    // "Oh! Don't worry![f000]븁\u0000\nI'll take care of healing\nour Pokémon, OK?[f000]븁\u0000\nReady? Let's go![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_OhDontWorryIll, 13, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, ReversalMountain10_Movement_BiancaMeeting_Player
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    WorkSet 0x8000, 13
    WorkSet 0x8001, 7
    WorkSet 0x8002, 1
    WorkSet 0x8003, 4
    WorkSet 0x8004, 10538
    RTCallGlobal SCRIPT_ID(ActorPair_Global_Start)
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_REVERSAL_MOUNTAIN_SEEN_BIANCA_MEETING
    WorkSetConst EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_HEATRAN_STATE, 1
    HollowRivalSetValue 1, 20
    VMJump L_01C3

L_013C:
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0157
    PlayerSetSpecialSequence 1

L_0157:
    ActorCommandExec 13, ReversalMountain10_Movement_BiancaMeeting_Npc13_1
    ActorCommandWait
    // "There's still something I want to\nlook for in Reversal Mountain.[f000]븀\u0000\nCome with me![f000]븁\u0000\nDon't worry. I'll take care of healing\nour Pokémon, OK?[f000]븁\u0000\nOK, here we go![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_TheresStillSomethingWant, 13, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, ReversalMountain10_Movement_BiancaMeeting_Player
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    WorkSet 0x8000, 13
    WorkSet 0x8001, 7
    WorkSet 0x8002, 1
    WorkSet 0x8003, 4
    WorkSet 0x8004, 10538
    RTCallGlobal SCRIPT_ID(ActorPair_Global_Start)
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000

L_01C3:
    WorkSetConst EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_LEAVE_STATE, 2
    FlagSet EVENT_FLAG_REVERSAL_MOUNTAIN_HIDE_BIANCA_MEETING
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

ReversalMountain10_Movement_BiancaMeeting_Npc13_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

ReversalMountain10_Trigger_BiancaLeave:
    ActorsPauseAll
    WordSetPlayerName 0
    VMCall L_038F
    // "Oh! I want to do a little\nmore looking around.[f000]븀\u0000\nWant to split up for now?"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_OhWantLittleMore, 254, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02BE
    VMStackPush EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_HEATRAN_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0241
    // "OK, then![f000]븁\u0000\nI want to do a little more research\nabout where Heatran might be![f000]븁\u0000\nThank you for coming with me!\nBe careful on the rest of your journey![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_OkThenWantLittle, 254, 0, 0
    WorkSetConst EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_LEAVE_STATE, 3
    FlagSet EVENT_FLAG_REVERSAL_MOUNTAIN_HIDE_BIANCA_MEETING
    FlagReset EVENT_FLAG_REVERSAL_MOUNTAIN_HIDE_BIANCA_UNDELLA
    VMJump L_0251

L_0241:
    // "Oh, OK![f000]븁\u0000\nI want to do a little more\ninvestigating about Heatran.[f000]븁\u0000\nHeatran is a very rarely seen Pokémon,\nso if I find out more about it,[f000]븀\u0000\nProfessor Juniper will be really happy![f000]븁\u0000\nThanks for helping me!\nBe careful on your journey![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_OhOkWantLittle, 254, 0, 0
    FlagReset EVENT_FLAG_REVERSAL_MOUNTAIN_HIDE_BIANCA_MEETING

L_0251:
    MessageWindowCloseAll
    ActorWalkRoute 254, 8, 9, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 254, ReversalMountain10_Movement_BiancaLeave_Npc254
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 6
    WorkSet 0x8001, 0
    RTCallGlobal SCRIPT_ID(ActorPair_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMStackPush EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_LEAVE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_02B8
    ActorCommandExec 255, ReversalMountain10_Movement_BiancaLeave_Player
    ActorCommandWait
    RTReserveScript SCRIPT_ID(ReversalMountain8_Event_AfterBiancaLeave)
    MapChangeWarp ZONE_REVERSAL_MOUNTAIN_8, 29, 4, 2

L_02B8:
    VMJump L_02DC

L_02BE:
    // "OK! Then let's do a little more\nlooking around![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_OkThenLetsLittle, 254, 0, 0
    MessageWindowCloseAll
    ActorPairSetMoveEnable 1
    ActorCommandExec 255, ReversalMountain10_Movement_BiancaMeeting_Player
    ActorCommandWait
    ActorPairSetMoveEnable 0

L_02DC:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ReversalMountain10_Trigger_BiancaHere:
    ActorsPauseAll
    WordSetPlayerName 0
    PlayerGetDirection 0x8020
    ActorCommandExec 254, ReversalMountain10_Movement_BiancaMeeting_Npc13_2
    VMSleep 8
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0318
    ActorCommandExec 255, ReversalMountain10_Movement_BiancaLeave_Npc254
    VMJump L_0320

L_0318:
    ActorCommandExec 255, ReversalMountain10_Movement_BiancaHere_Player

L_0320:
    ActorCommandWait
    ActorCommandExec 254, ReversalMountain10_Movement_BiancaHere_Npc254
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_034D
    ActorCommandExec 254, ReversalMountain10_Movement_BiancaHere_Player
    VMJump L_0355

L_034D:
    ActorCommandExec 254, ReversalMountain10_Movement_BiancaLeave_Npc254

L_0355:
    ActorCommandWait
    // "Oh! [f000]Ā\u0001\u0000![f000]븁\u0000\nHere! This is the place!\nLet's look around a little![f000]븁\u0000"
    // "Oh! [f000]Ā\u0001\u0000![f000]븁\u0000\nHere! This is the place!\nLet's look around a little![f000]븁\u0000"
    ActorMessageGendered 1024, ReversalMountain10_Text_OhHerePlaceLets, ReversalMountain10_Text_OhHerePlaceLets_2, 254, 0, 0
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_REVERSAL_MOUNTAIN_BIANCA_HEATRAN_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

ReversalMountain10_Npc_Model249:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Reversal Mountain... I wonder...\nCould a Magma Stone be in there?[f000]븁\u0000\nHave you heard of it?\nThey say a Magma Stone was found[f000]븀\u0000\nin a volcano in the distant Sinnoh region.[f000]븁\u0000\nApparently, it had something\nto do with Heatran!"
    ParentActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_ReversalMountainWonderCould, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_038F:
    PlayerGetDirection 0x8020
    WorkCmpConst 0x8020, 2
    VMJumpIf CMP_EQ, L_03A6
    VMJump L_03BC

L_03A6:
    ActorCommandExec 255, ReversalMountain10_Movement_BiancaHere_Player
    ActorCommandExec 254, ReversalMountain10_Movement_Model249_Npc254_1
    VMJump L_0437

L_03BC:
    WorkCmpConst 0x8020, 3
    VMJumpIf CMP_EQ, L_03CF
    VMJump L_03E5

L_03CF:
    ActorCommandExec 255, ReversalMountain10_Movement_BiancaLeave_Npc254
    ActorCommandExec 254, ReversalMountain10_Movement_Model249_Npc254_2
    VMJump L_0437

L_03E5:
    WorkCmpConst 0x8020, 0
    VMJumpIf CMP_EQ, L_03F8
    VMJump L_040E

L_03F8:
    ActorCommandExec 255, ReversalMountain10_Movement_Model249_Player
    ActorCommandExec 254, ReversalMountain10_Movement_Model249_Npc254_3
    VMJump L_0437

L_040E:
    WorkCmpConst 0x8020, 1
    VMJumpIf CMP_EQ, L_0421
    VMJump L_0437

L_0421:
    ActorCommandExec 255, ReversalMountain10_Movement_BiancaHere_Npc254
    ActorCommandExec 254, ReversalMountain10_Movement_Model249_Npc254_4
    VMJump L_0437

L_0437:
    ActorCommandWait
    VMReturn

ReversalMountain10_Npc_ScientistHabitat:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_REVERSAL_MOUNTAIN_TALKED_TO_HABITAT_SCIENTIST
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04D5
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "You strike me as the type\nwho fills out the Habitat List![f000]븁\u0000\nC'mon, tell me what kind of Pokémon\nlive in Reversal Mountain![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_StrikeTypeWhoFills, 0, 0
    PokemonDexCheckHabitatList 461, 0, 0, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04C1
    // "Huh! That's amazing.\nSo these Pokémon live here, then![f000]븁\u0000\nThanks for showing me something good!\nLet me pay you back with this![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_HuhThatsAmazingThese, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 381
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_REVERSAL_MOUNTAIN_TALKED_TO_HABITAT_SCIENTIST
    // "False Swipe leaves a Pokémon\nwith 1 HP when it would have fainted.[f000]븁\u0000\nIt's a very restrained move.[f000]븁\u0000\nIt's a great TM to use for catching\nPokémon and filling out the Habitat List!"
    ParentActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_FalseSwipeLeavesPokemon, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_04CF

L_04C1:
    // "Oh... Still looking into it, huh?[f000]븁\u0000\nSome of the Pokémon are on the\noutside of Reversal Mountain as well."
    ParentActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_OhStillLookingInto, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_04CF:
    VMJump L_04E9

L_04D5:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "False Swipe leaves a Pokémon\nwith 1 HP when it would have fainted.[f000]븁\u0000\nIt's a very restrained move.[f000]븁\u0000\nIt's a great TM to use for catching\nPokémon and filling out the Habitat List!"
    ParentActorMessage MSGFILE_SCRIPT, ReversalMountain10_Text_FalseSwipeLeavesPokemon, 0, 0
    LastKeyWait
    ActorMessageClose

L_04E9:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

ReversalMountain10_Movement_BiancaMeeting_Player:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

ReversalMountain10_Movement_BiancaLeave_Player:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

ReversalMountain10_Movement_Model249_Npc254_3:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

ReversalMountain10_Movement_Model249_Npc254_4:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

ReversalMountain10_Movement_Model249_Npc254_1:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

ReversalMountain10_Movement_Model249_Npc254_2:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

ReversalMountain10_Movement_BiancaHere_Npc254:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

ReversalMountain10_Movement_Model249_Player:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

ReversalMountain10_Movement_BiancaLeave_Npc254:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

ReversalMountain10_Movement_BiancaHere_Player:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

ReversalMountain10_Movement_BiancaMeeting_Npc13_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
