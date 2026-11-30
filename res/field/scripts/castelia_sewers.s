#include "asm/field_script.inc"
#include "text/script/castelia_sewers.h"

    ScriptEntry CasteliaSewers_Init_Setup
    ScriptEntry CasteliaSewers_Init_Load
    ScriptEntry CasteliaSewers_Trigger_TeamPlasmaBattle
    ScriptEntry CasteliaSewers_Trigger_RivalHurry
    ScriptEntry CasteliaSewers_Trigger_DroppedSomething
    ScriptEntry CasteliaSewers_Npc_PersonDroppedSomething
    ScriptEntry CasteliaSewers_Npc_ClerkReturned
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0

CasteliaSewers_Init_Setup:
    VMStackPush EVENT_WORK_CASTELIA_SEWERS_TEAM_PLASMA_BATTLE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0063
    FlagReset EVENT_FLAG_CASTELIA_SEWERS_HIDE_RIVAL_PASSERBY

L_0063:
    VMHalt

CasteliaSewers_Init_Load:
    VMHalt

CasteliaSewers_Trigger_RivalHurry:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0088
    VMCall L_026B
    VMJump L_008E

L_0088:
    VMCall L_0094

L_008E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0094:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    PlayerGetGPosition 0x8021, 0x8022
    ActorGetGPosition 0, 0x8023, 0x8024
    WorkSub 0x8021, 2
    VMStackPush 0x8022
    VMStackPush 0x8024
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_00DB
    ActorWalkRoute 0, 0x8021, 0x8022, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 0, CasteliaSewers_Movement_RivalHurry_Npc0
    ActorCommandWait

L_00DB:
    // "[f000]Ā\u0001\u0001: [f000]Ā\u0001\u0000!\nI need you to get tougher![f000]븁\u0000\nEven I'm going to have trouble\ntaking them on all by myself...[f000]븁\u0000\nAnyway, it's OK!\nI'll take care of healing our Pokémon![f000]븁\u0000\nI'm counting on you, [f000]Ā\u0001\u0000!\nAre you ready to go?"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_NeedGetTougherEven, 0, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0251
    // "[f000]Ā\u0001\u0001: OK!\nLet's find Team Plasma![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_OkLetsFindTeam, 0, 0, 0
    MessageWindowCloseAll
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0127
    PlayerSetSpecialSequence 1

L_0127:
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_1
    ActorCommandWait
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0194
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    WorkSet 0x8000, 0
    WorkSet 0x8001, 6
    WorkSet 0x8002, 1
    WorkSet 0x8003, 588
    WorkSet 0x8004, 10540
    RTCallGlobal SCRIPT_ID(ActorPair_Global_Start)
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_0241

L_0194:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01F7
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    WorkSet 0x8000, 0
    WorkSet 0x8001, 6
    WorkSet 0x8002, 1
    WorkSet 0x8003, 589
    WorkSet 0x8004, 10540
    RTCallGlobal SCRIPT_ID(ActorPair_Global_Start)
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    VMJump L_0241

L_01F7:
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    WorkSet 0x8000, 0
    WorkSet 0x8001, 6
    WorkSet 0x8002, 1
    WorkSet 0x8003, 590
    WorkSet 0x8004, 10540
    RTCallGlobal SCRIPT_ID(ActorPair_Global_Start)
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000

L_0241:
    FlagSet EVENT_FLAG_CASTELIA_SEWERS_HIDE_RIVAL_PASSERBY
    HollowRivalSetValue 1, 2
    VMJump L_0269

L_0251:
    // "[f000]Ā\u0001\u0001: C'mon!\nHurry up and get ready![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_CmonHurryUpGet, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_2
    ActorCommandWait

L_0269:
    VMReturn

L_026B:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_029E
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_3
    ActorCommandExec 254, CasteliaSewers_Movement_RivalHurry_Npc254_1
    VMJump L_02D7

L_029E:
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02C7
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_4
    ActorCommandExec 254, CasteliaSewers_Movement_RivalHurry_Npc254_2
    VMJump L_02D7

L_02C7:
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_4
    ActorCommandExec 254, CasteliaSewers_Movement_RivalHurry_Npc254_2

L_02D7:
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: I suppose.\nGoing to step outside for a minute?"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_SupposeGoingStepOutside, 254, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_036A
    // "[f000]Ā\u0001\u0001: C'mon!\nHurry up and get ready![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_CmonHurryUpGet, 254, 0, 0
    MessageWindowCloseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorWalkRoute 254, 81, 20, 1, 8, 0
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_2
    ActorCommandWait
    ActorCommandExec 254, CasteliaSewers_Movement_RivalHurry_Npc0
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 2000
    WorkSet 0x8001, 0
    RTCallGlobal SCRIPT_ID(ActorPair_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagReset EVENT_FLAG_CASTELIA_SEWERS_HIDE_RIVAL_PASSERBY
    HollowRivalSetValue 1, 3
    ActorAdd 0
    ActorDelete 254
    VMJump L_0388

L_036A:
    // "[f000]Ā\u0001\u0001: OK!\nLet's find Team Plasma![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_OkLetsFindTeam, 254, 0, 0
    MessageWindowCloseAll
    ActorPairSetMoveEnable 1
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_1
    ActorCommandWait
    ActorPairSetMoveEnable 0

L_0388:
    VMReturn
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaSewers_Trigger_TeamPlasmaBattle:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    PlayerGetGPosition 0x8021, 0x8022
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x338000, 0, 0x65000, 32
    ActorWalkRoute 255, 52, 8, 1, 8, 0
    ActorWalkRoute 254, 50, 8, 1, 8, 0
    ActorCommandWait
    EvCameraWait
    WordSetPlayerName 0
    // "Hey![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_Hey, 254, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_1
    ActorCommandExec 2, CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_1
    ActorCommandWait
    // "Team Plasma: What do you want?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_TeamPlasmaWhatWant, 1, 3, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Team Plasma!\nYou villains![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_TeamPlasmaVillains, 254, 4, 0
    MessageWindowCloseAll
    // "Team Plasma: What?\nDon't treat us like villains![f000]븁\u0000\nAnd don't interfere with our\nplans to liberate Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_TeamPlasmaWhatDont, 1, 3, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Liberate? Ha!\nYou're just ordinary Pokémon thieves![f000]븁\u0000\nAnd what's more, you use those\nstolen Pokémon like they're tools![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_LiberateHaYoureJust, 254, 4, 0
    MessageWindowCloseAll
    // "Team Plasma: Shaddap!\nHand over your Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_TeamPlasmaShaddapHand, 1, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 254, CasteliaSewers_Movement_RivalHurry_Npc0
    VMSleep 4
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_4
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: Let's do this, [f000]Ā\u0001\u0000![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_Lets, 254, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 254, CasteliaSewers_Movement_RivalHurry_Player_3
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_3
    ActorCommandWait
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04A4
    CallTrainerMultiBattle 588, 342, 356, 0
    VMJump L_04D1

L_04A4:
    VMStackPush EVENT_WORK_STARTER
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04C7
    CallTrainerMultiBattle 589, 342, 356, 0
    VMJump L_04D1

L_04C7:
    CallTrainerMultiBattle 590, 342, 356, 0

L_04D1:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0529
    PokemonPartyGetCount 0x8008, 2
    VMStackPush 0x8008
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0503
    PokemonPartyRecoverAll

L_0503:
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x338000, 0, 0x65000, 1
    EvCameraWait
    CallTrainerBattleEnd
    VMJump L_052B

L_0529:
    CallTrainerLose

L_052B:
    // "Team Plasma: They're really tough![f000]븁\u0000\nBut whatever!\nWe've got the Pokémon we need![f000]븀\u0000\nNow, we flee![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_TeamPlasmaTheyreReally, 1, 3, 0
    MessageWindowCloseAll
    ActorCommandExec 1, CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_2
    VMSleep 4
    ActorCommandExec 2, CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_3
    VMSleep 8
    ActorCommandExec 255, CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_1
    ActorCommandExec 254, CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_1
    ActorCommandWait
    ActorDelete 1
    ActorDelete 2
    // "[f000]Ā\u0001\u0001: Tch!\nThey run away like Patrat![f000]븁\u0000\nOK! Let's go farther inside!\nThere might be more in there![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_TchTheyRunAway, 254, 4, 0
    MessageWindowCloseAll
    // "???: I don't think that's\nnecessary, you two.[f000]븁\u0000"
    InfoMessage CasteliaSewers_Text_DontThinkThatsNecessary, 1
    MessageWindowCloseAll
    ActorCommandExec 255, CasteliaSewers_Movement_TeamPlasmaBattle_Player
    ActorCommandExec 254, CasteliaSewers_Movement_TeamPlasmaBattle_Player
    ActorCommandWait
    ActorWalkRoute 20, 51, 7, 0, 8, 0
    VMSleep 40
    ActorCommandExec 254, CasteliaSewers_Movement_RivalHurry_Player_3
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_3
    ActorCommandWait
    ActorCommandExec 20, CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_1
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: Could you be\nGym Leader Burgh?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_CouldGymLeaderBurgh, 254, 4, 0
    MessageWindowCloseAll
    // "Burgh: Yessir! One and the same!\nI'm Burgh.[f000]븁\u0000\nAnd there was no one suspicious\nbeyond here![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_BurghYessirOneSame, 20, 5, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Is that...so?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_IsThatSo, 254, 4, 0
    MessageWindowCloseAll
    // "Burgh: Yes indeedy![f000]븁\u0000\nI'm concerned about\nTeam Plasma as well.[f000]븁\u0000\nMore importantly, shall\nwe leave this place?[f000]븁\u0000\nFor some reason,\nthis sewer is bugging me.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_BurghYesIndeedyIm, 20, 5, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Huh...[f000]븁\u0000\nDidn't you and the other Gym Leaders\nfight Team Plasma two years ago?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_HuhDidntOtherGym, 254, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 254, CasteliaSewers_Movement_RivalHurry_Npc0
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_4
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: Thanks for your help.\nHere, use this![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_ThanksHelpHereUse, 254, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 254, CasteliaSewers_Movement_RivalHurry_Player_2
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 423
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "I'll find those other\nTeam Plasma punks![f000]븁\u0000\nI... I'll never forgive Pokémon thieves!\nNo way![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_IllFindThoseOther, 254, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 254, CasteliaSewers_Movement_TeamPlasmaBattle_Npc254
    VMSleep 8
    ActorCommandExec 255, CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_1
    ActorCommandWait
    ActorWalkRoute 20, 50, 8, 0, 8, 0
    ActorCommandWait
    // "Burgh: He's gone...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_BurghHesGone, 20, 4, 0
    MessageWindowCloseAll
    // "???: You there![f000]븁\u0000"
    InfoMessage CasteliaSewers_Text_There, 1
    InfoMessageClose
    ActorCommandExec 255, CasteliaSewers_Movement_TeamPlasmaBattle_Player
    VMSleep 4
    ActorCommandExec 20, CasteliaSewers_Movement_TeamPlasmaBattle_Player
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorSetGPosition 19, 51, 0, 0, 1
    ActorCommandExec 20, CasteliaSewers_Movement_RivalHurry_Player_3
    VMSleep 4
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_3
    VMSleep 4
    SEWait
    ActorCommandWait
    ActorCommandExec 19, CasteliaSewers_Movement_TeamPlasmaBattle_Npc19_1
    ActorCommandWait
    // "That was an excellent demonstration\nof battling. The way you brought out[f000]븀\u0000\nthe power of your Pokémon against[f000]븀\u0000\nan opponent like Team Plasma...[f000]븁\u0000\nAstounding. Simply astounding.\nInteresting as well. I see...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_ExcellentDemonstrationBattlingWay, 19, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 19, CasteliaSewers_Movement_TeamPlasmaBattle_Npc19_2
    VMSleep 40
    ActorCommandExec 20, CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_1
    ActorCommandExec 255, CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_1
    ActorCommandWait
    ActorCommandExec 20, CasteliaSewers_Movement_TeamPlasmaBattle_Npc20_1
    ActorCommandWait
    // "Burgh: Who...was that?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_BurghWho, 20, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 20, CasteliaSewers_Movement_RivalHurry_Npc0
    VMSleep 4
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_4
    ActorCommandWait
    // "Well. No matter.\nWhat are you going to do?[f000]븁\u0000\nYou can stay here\nand train your Pokémon.[f000]븁\u0000\nOr maybe you should come\nchallenge me, the Gym Leader![f000]븁\u0000\nBe seeing you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_WellNoMatterWhat, 20, 4, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 32
    ActorCommandExec 20, CasteliaSewers_Movement_TeamPlasmaBattle_Npc20_2
    VMSleep 12
    ActorCommandExec 255, CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_1
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 2000
    WorkSet 0x8001, 0
    RTCallGlobal SCRIPT_ID(ActorPair_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorDelete 254
    ActorDelete 19
    ActorDelete 20
    ActorDelete 21
    WorkSetConst EVENT_WORK_CASTELIA_SEWERS_TEAM_PLASMA_BATTLE_STATE, 1
    WorkSetConst EVENT_WORK_CASTELIA_CITY_12_IRIS_SEWERS_STATE, 3
    FlagSet EVENT_FLAG_CASTELIA_SEWERS_HIDE_RIVAL_PASSERBY
    FlagSet EVENT_FLAG_CASTELIA_SEWERS_HIDE_TEAM_PLASMA_PASSERBYS
    FlagSet EVENT_FLAG_CASTELIA_SEWERS_HIDE_PERSON_DROPPED_SOMETHING
    FlagSet EVENT_FLAG_CASTELIA_CITY_3_HIDE_GYM_GUIDE
    HollowRivalSetValue 1, 4
    MedalDiscover 58
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaSewers_Trigger_DroppedSomething:
    ActorsPauseAll
    ActorCommandExec 21, CasteliaSewers_Movement_DroppedSomething_Npc21
    VMSleep 40
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_3
    ActorCommandWait
    // "Waitasecond![f000]븁\u0000\nI dropped something here!\nJust wait until I find it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_WaitasecondDroppedSomethingHere_2, 21, 0, 0
    MessageWindowCloseAll
    ActorPairSetMoveEnable 1
    ActorCommandExec 21, CasteliaSewers_Movement_RivalHurry_Npc0
    ActorCommandExec 255, CasteliaSewers_Movement_RivalHurry_Player_2
    ActorCommandWait
    ActorPairSetMoveEnable 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaSewers_Npc_PersonDroppedSomething:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Waitasecond![f000]븁\u0000\nI dropped something here!\nJust wait until I find it!"
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_WaitasecondDroppedSomethingHere, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CasteliaSewers_Npc_ClerkReturned:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Phew...\nI finally made it back here.[f000]븁\u0000\nAre you going farther inside?\nThere's nothing in there but Trainers."
    ParentActorMessage MSGFILE_SCRIPT, CasteliaSewers_Text_PhewFinallyMadeBack, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

CasteliaSewers_Movement_DroppedSomething_Npc21:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_2:
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 4
    Move MOVEMENT_WALK_RIGHT_4F, 9
    MoveEnd

CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_3:
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_DOWN_4F, 4
    Move MOVEMENT_WALK_RIGHT_4F, 9
    MoveEnd
    VMHalt
    .byte 0x01
    .balign 4, 0
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CasteliaSewers_Movement_TeamPlasmaBattle_Npc254:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 9
    MoveEnd

CasteliaSewers_Movement_TeamPlasmaBattle_Npc19_1:
    Move MOVEMENT_WALK_DOWN_8F, 5
    MoveEnd

CasteliaSewers_Movement_TeamPlasmaBattle_Npc19_2:
    Move MOVEMENT_WALK_DOWN_8F, 5
    Move MOVEMENT_WALK_RIGHT_8F, 10
    MoveEnd

CasteliaSewers_Movement_TeamPlasmaBattle_Npc20_2:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 9
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

CasteliaSewers_Movement_RivalHurry_Player_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaSewers_Movement_RivalHurry_Player_1:
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

CasteliaSewers_Movement_RivalHurry_Npc254_1:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd
    VMHalt
    .byte 0x01
    .byte 0x00
    .byte 0xfe
    .balign 4, 0

CasteliaSewers_Movement_RivalHurry_Npc254_2:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd

CasteliaSewers_Movement_RivalHurry_Player_3:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CasteliaSewers_Movement_TeamPlasmaBattle_TeamPlasmaGruntM_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CasteliaSewers_Movement_RivalHurry_Player_4:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CasteliaSewers_Movement_RivalHurry_Npc0:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CasteliaSewers_Movement_TeamPlasmaBattle_Player:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

CasteliaSewers_Movement_TeamPlasmaBattle_Npc20_1:
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
