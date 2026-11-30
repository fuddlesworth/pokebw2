#include "asm/field_script.inc"
#include "text/script/pinwheel_forest_2.h"

    ScriptEntry PinwheelForest2_Bg_MossySurface
    ScriptEntry PinwheelForest2_Sign_TrainerTips
    ScriptEntry PinwheelForest2_Trigger_Empty
    ScriptEntry PinwheelForest2_Trigger_GormCheren
    ScriptEntry PinwheelForest2_Event_CherenMeeting
    ScriptEntry PinwheelForest2_Npc_ScientistHabitat
    ScriptEntry PinwheelForest2_Npc_LegendaryPokemon
    ScriptEntry PinwheelForest2_Npc_LapAround
    ScriptEntry PinwheelForest2_Npc_HikerTrees
    ScriptEntry PinwheelForest2_Npc_ScientistWouldntItBeNice
    ScriptEntry PinwheelForest2_Init_SetRivalValue
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0

PinwheelForest2_Init_SetRivalValue:
    VMStackPush EVENT_WORK_PINWHEEL_FOREST_2_GORM_CHEREN_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0065
    HollowRivalSetValue 2, 14

L_0065:
    VMHalt

PinwheelForest2_Trigger_Empty:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0088
    VMCall L_03D8
    VMJump L_008E

L_0088:
    VMCall L_0269

L_008E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PinwheelForest2_Trigger_GormCheren:
    ActorsPauseAll
    WordSetPlayerName 0
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 5
    WorkSet 0x8001, 0
    RTCallGlobal SCRIPT_ID(ActorPair_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorWalkRoute 255, 43, 30, 0, 8, 1
    ActorCommandExec 21, PinwheelForest2_Movement_GormCheren_Npc21_1
    ActorCommandWait
    ActorNew 43, 41, 0, 251, 190, 0
    ActorWalkRoute 251, 43, 32, 0, 4, 1
    ActorCommandWait
    // "Gorm: Boo![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_GormBoo, 251, 4, 1
    ActorMessageClose
    ActorCommandExec 255, PinwheelForest2_Movement_GormCheren_Player_1
    ActorCommandExec 21, PinwheelForest2_Movement_GormCheren_Player_1
    ActorCommandWait
    // "I am Gorm. I was once one\nof Team Plasma's Seven Sages.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_AmGormOnceOne, 251, 4, 0
    MessageWindowCloseAll
    // "Cheren: Team Plasma's finished.[f000]븁\u0000\nDespite that, you still haven't given up?\nAre you here planning something?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_CherenTeamPlasmasFinished, 21, 5, 0
    MessageWindowCloseAll
    // "Gorm: Wait one moment!\nI have no plans to confront you.[f000]븁\u0000\nI don't mean to disappoint you,\nbut I doubt I'm a match for either[f000]븀\u0000\nof you in the first place...[f000]븁\u0000\nHm?\nWhat happened to your glasses?[f000]븁\u0000\nExcuse me, but that's not important.[f000]븁\u0000\nI learned of my old ally's recklessness,\nand I had come here to admonish him...[f000]븁\u0000\nBut the matter had already been\nresolved, and this place made me think...[f000]븁\u0000\nWhat did we believe in that made\nus try to steal the Dragon Skull?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_GormWaitOneMoment, 251, 4, 0
    // "A man who has committed a mistake\nand doesn't correct it[f000]븀\u0000\nis committing another mistake.[f000]븁\u0000\nDo you understand what this means?[f000]븁\u0000\nAvoiding all mistakes is impossible,\nbut not fixing mistakes you've made--[f000]븀\u0000\nthat is truly foolish.[f000]븁\u0000\nThat being said, this doesn't\nreally concern you, does it?[f000]븁\u0000\nWell then, Trainers, may you and your\nPokémon be well.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_ManWhoHasCommitted, 251, 4, 0
    MessageWindowCloseAll
    ActorCommandExec 251, PinwheelForest2_Movement_GormCheren_Npc251
    VMSleep 16
    ActorCommandExec 255, PinwheelForest2_Movement_GormCheren_Player_2
    ActorCommandExec 21, PinwheelForest2_Movement_GormCheren_Player_2
    ActorCommandWait
    // "Cheren: You know...[f000]븁\u0000\nIf it wasn't for Ghetsis,\nhe might've chosen another path...[f000]븁\u0000\nOr maybe not. He was the one who\ndecided to follow Ghetsis, after all...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_CherenKnowIfWasnt, 21, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 21, PinwheelForest2_Movement_GormCheren_Npc21_2
    ActorCommandWait
    // "That aside, thank you![f000]븁\u0000\nYour help made this\ninvestigation go smoothly.[f000]븁\u0000\nThis is my thanks!\nCome on, just take it![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_AsideThankHelpMade, 21, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 252
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    // "OK! Be seeing you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_OkSeeing, 21, 5, 0
    MessageWindowCloseAll
    ActorCommandExec 21, PinwheelForest2_Movement_GormCheren_Npc21_3
    ActorCommandWait
    ActorDelete 21
    ActorDelete 251
    ActorDelete 24
    WorkSetConst EVENT_WORK_PINWHEEL_FOREST_2_GORM_CHEREN_STATE, 1
    FlagSet EVENT_FLAG_PINWHEEL_FOREST_2_HIDE_CHEREN_SCENE
    FlagSet EVENT_FLAG_PINWHEEL_FOREST_2_HIDE_LEGENDARY_POKEMON
    HollowRivalSetValue 2, 0
    FlagReset EVENT_FLAG_ASPERTIA_CITY_GYM_HIDE_CHEREN
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PinwheelForest2_Movement_GormCheren_Player_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PinwheelForest2_Movement_GormCheren_Npc21_1:
    Move MOVEMENT_WALK_UP_8F, 2
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 2
    MoveEnd

PinwheelForest2_Movement_GormCheren_Npc21_3:
    Move MOVEMENT_WALK_RIGHT_8F, 7
    MoveEnd

PinwheelForest2_Movement_GormCheren_Npc251:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_WALK_RIGHT_8F, 8
    MoveEnd

PinwheelForest2_Event_CherenMeeting:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    WorkSetConst 0x8008, 5
    WorkAdd 0x8008, EVENT_WORK_PINWHEEL_FOREST_2_CHEREN_MEETING_COUNTER
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorMessage MSGFILE_SCRIPT, 0x8008, 254, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMStackPush EVENT_WORK_PINWHEEL_FOREST_2_CHEREN_MEETING_COUNTER
    VMStackPushConst 4
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0263
    WorkAdd EVENT_WORK_PINWHEEL_FOREST_2_CHEREN_MEETING_COUNTER, 1

L_0263:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0269:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    PlayerGetGPosition 0x8021, 0x8022
    ActorGetGPosition 21, 0x8023, 0x8024
    VMStackPush 0x8022
    VMStackPush 0x8024
    VMStackCmp CMP_NE
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_02B4
    DebugPrint 99
    ActorWalkRoute 21, 68, 0x8022, 0, 8, 0
    ActorCommandWait

L_02B4:
    VMStackPush 0x8022
    VMStackPush 0x8024
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_02D1
    ActorCommandExec 21, PinwheelForest2_Movement_GormCheren_Player_2
    ActorCommandWait

L_02D1:
    VMStackPushFlag EVENT_FLAG_PINWHEEL_FOREST_2_SEEN_CHEREN_MEETING
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02F6
    // "Cheren: Hey, nice timing![f000]븁\u0000\nI heard that Team Plasma was seen\nin Pinwheel Forest...[f000]븁\u0000\nCould you help me look for them?"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_CherenHeyNiceTiming, 21, 1, 0
    VMJump L_0302

L_02F6:
    // "Cheren: Team Plasma was seen inside\nPinwheel Forest...[f000]븁\u0000\nBut you already know that.\nWill you help me look for them?"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_CherenTeamPlasmaSeen, 21, 1, 0

L_0302:
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03A6
    // "Thank you![f000]븁\u0000\nThis is a good opportunity for me\nto see up close what you can really do.[f000]븀\u0000\nI suppose I'll follow your lead.[f000]븁\u0000\nLeave recovery to me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_ThankGoodOpportunitySee, 21, 1, 0
    MessageWindowCloseAll
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0342
    PlayerSetSpecialSequence 1

L_0342:
    ActorCommandExec 255, PinwheelForest2_Movement_CherenMeeting_Player_1
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    WorkSet 0x8000, 21
    WorkSet 0x8001, 5
    WorkSet 0x8002, 0
    WorkSet 0x8003, 632
    WorkSet 0x8004, 5
    RTCallGlobal SCRIPT_ID(ActorPair_Global_Start)
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_PINWHEEL_FOREST_2_SEEN_CHEREN_MEETING
    WorkSetConst EVENT_WORK_LOCAL_0F, 0
    VMJump L_03D6

L_03A6:
    ActorCommandExec 21, PinwheelForest2_Movement_CherenMeeting_Npc21_1
    ActorCommandWait
    // "We don't know how many there are,\nso splitting up doesn't seem like[f000]븀\u0000\na very good tactic.[f000]븁\u0000\nGot it! I'll wait here until\nyou're ready to go![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_WeDontKnowHow, 21, 1, 0
    MessageWindowCloseAll
    ActorCommandExec 21, PinwheelForest2_Movement_CherenMeeting_Npc21_2
    ActorCommandExec 255, PinwheelForest2_Movement_CherenMeeting_Player_2
    ActorCommandWait
    WorkSetConst EVENT_WORK_LOCAL_0F, 1

L_03D6:
    VMReturn

L_03D8:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    ActorCommandExec 255, PinwheelForest2_Movement_GormCheren_Npc21_2
    ActorCommandExec 254, PinwheelForest2_Movement_CherenMeeting_Npc21_2
    ActorCommandWait
    // "Cheren: Stop![f000]븁\u0000\nIf you go past here, we'll leave\nthe Pinwheel Forest.[f000]븁\u0000\nWe still haven't found Team Plasma,\nbut do you need to leave for a minute?"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_CherenStopIfGo, 254, 0, 0
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_046F
    // "We don't know how many there are,\nso splitting up doesn't seem like[f000]븀\u0000\na very good tactic.[f000]븁\u0000\nGot it! I'll wait here until\nyou're ready to go![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_WeDontKnowHow, 254, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 5
    WorkSet 0x8001, 0
    RTCallGlobal SCRIPT_ID(ActorPair_Global_End)
    VMStackPop 0x8001
    VMStackPop 0x8000
    PlayerGetGPosition 0x8021, 0x8022
    ActorWalkRoute 21, 67, 69, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 21, PinwheelForest2_Movement_GormCheren_Player_2
    ActorCommandExec 255, PinwheelForest2_Movement_CherenMeeting_Player_2
    ActorCommandWait
    VMJump L_048D

L_046F:
    // "Thank you![f000]븁\u0000\nThis is a good opportunity for me\nto see up close what you can really do.[f000]븀\u0000\nI suppose I'll follow your lead.[f000]븁\u0000\nLeave recovery to me![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_ThankGoodOpportunitySee, 254, 0, 0
    MessageWindowCloseAll
    ActorPairSetMoveEnable 1
    ActorCommandExec 255, PinwheelForest2_Movement_CherenMeeting_Player_1
    ActorCommandWait
    ActorPairSetMoveEnable 0

L_048D:
    VMReturn

PinwheelForest2_Npc_LegendaryPokemon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The legendary Pokémon...\nIs it true it was really beyond here?"
    ParentActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_LegendaryPokemonTrueReally, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 24, PinwheelForest2_Movement_GormCheren_Player_2
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PinwheelForest2_Npc_LapAround:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'm going to do a lap around Unova\nclockwise from Nimbasa City[f000]븀\u0000\nwithout healing my Pokémon![f000]븁\u0000\nIt's the Unova Spartan Marathon,\nand next time, I'm going to race!"
    ParentActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_ImGoingLapAround, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PinwheelForest2_Npc_HikerTrees:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "We're thinning trees to\nprotect the forest.[f000]븁\u0000\nThat's why we're having Pokémon\ncut down trees.[f000]븁\u0000\nWhen there are too many trees,\nthe whole forest gets weaker...[f000]븁\u0000\nThese trees are being cut down\nso the whole forest will thrive..."
    ParentActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_WereThinningTreesProtect, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PinwheelForest2_Npc_ScientistWouldntItBeNice:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Ah, wouldn't it be nice if the Pokémon\nliving in the forest liked the sunbeams[f000]븀\u0000\nfiltering through the leaves, too!"
    ParentActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_AhWouldntNiceIf, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PinwheelForest2_Bg_MossySurface:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "The surface is covered with moss.\nTouching it feels good somehow."
    InfoMessage PinwheelForest2_Text_SurfaceCoveredMossTouching, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PinwheelForest2_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nA forest is likely to contain many\nwell-hidden items![f000]븁\u0000\nThey may be hard to find,\nso look carefully!"
    MessagePlaceSign PinwheelForest2_Text_TrainerTipsForestLikely, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_PINWHEEL_FOREST_2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PinwheelForest2_Movement_CherenMeeting_Npc21_1:
    Move MOVEMENT_ANIM_WAIT_END_INIT11_ANIM_WAIT_END, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd

PinwheelForest2_Movement_CherenMeeting_Player_2:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

PinwheelForest2_Movement_CherenMeeting_Player_1:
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

PinwheelForest2_Movement_CherenMeeting_Npc21_2:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PinwheelForest2_Movement_GormCheren_Npc21_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PinwheelForest2_Movement_GormCheren_Player_2:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

PinwheelForest2_Npc_ScientistHabitat:
    ActorsPauseAll
    VMStackPushFlag EVENT_FLAG_PINWHEEL_FOREST_2_TALKED_TO_HABITAT_SCIENTIST
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0694
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Hi, Trainer.[f000]븁\u0000\nIf you have a Pokédex, could you show me\nyour Habitat List?[f000]븁\u0000\nI want to know about the Pokémon\nthat live in Pinwheel Forest.[f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_HiTrainerIfHave, 0, 0
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    PokemonDexCheckHabitatList 154, 0, 0, 0x8025
    PokemonDexCheckHabitatList 154, 1, 0, 0x8026
    PokemonDexCheckHabitatList 154, 2, 0, 0x8027
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8026
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8027
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0680
    // "Perfect!\nThis is my thanks![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_PerfectThanks, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 8
    WorkSet 0x8001, 5
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_PINWHEEL_FOREST_2_TALKED_TO_HABITAT_SCIENTIST
    // "Finding the Pokémon that can\nonly be found in the rustling grass[f000]븀\u0000\nis really amazing!"
    ParentActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_FindingPokemonCanOnly, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_068E

L_0680:
    // "You still have many meetings\nwaiting for you...[f000]븁\u0000\nTell me when you've encountered\nall of the Pokémon in Pinwheel Forest."
    ParentActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_StillHaveManyMeetings, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_068E:
    VMJump L_06A8

L_0694:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Finding the Pokémon that can\nonly be found in the rustling grass[f000]븀\u0000\nis really amazing!"
    ParentActorMessage MSGFILE_SCRIPT, PinwheelForest2_Text_FindingPokemonCanOnly, 0, 0
    LastKeyWait
    ActorMessageClose

L_06A8:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
