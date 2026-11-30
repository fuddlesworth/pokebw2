#include "asm/field_script.inc"
#include "text/script/route_20.h"

    ScriptEntry Route20_Trigger_HikerChallenge
    ScriptEntry Route20_Trigger_HikerJeromeBattle
    ScriptEntry Route20_Trigger_CherenMeeting
    ScriptEntry Route20_Npc_Hiker
    ScriptEntry Route20_Sign_Route20
    ScriptEntry Route20_Trigger_LeafPile
    ScriptEntry Route20_Init_SetSeason
    ScriptEntry Route20_Init_Empty
    ScriptEntry Route20_Npc_CherenCheckRoute
    ScriptEntry Route20_Npc_PlasmaGruntBattle
    ScriptEntry Route20_Npc_Model14
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

Route20_Init_SetSeason:
    WorkSetConst 0x8023, 0
    RTCGetSeason 0x8023
    VMStackPush 0x8023
    VMStackPushConst 2
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0067
    FlagSet EVENT_FLAG_ROUTE_20_HIDE_POKEMON_RANGERS
    VMJump L_006B

L_0067:
    FlagReset EVENT_FLAG_ROUTE_20_HIDE_POKEMON_RANGERS

L_006B:
    VMStackPush EVENT_WORK_ROUTE_20_CHEREN_HIKER_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0090
    ObjInitNPCGPosition 21, 1, 162, 65533, 668
    VMJump L_00AF

L_0090:
    VMStackPush EVENT_WORK_ROUTE_20_CHEREN_HIKER_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00AF
    ObjInitNPCGPosition 21, 1, 151, 2, 646

L_00AF:
    VMStackPush EVENT_WORK_ROUTE_20_CHEREN_HIKER_STATE
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_00CE
    ObjInitNPCGPosition 0, 1, 160, 2, 643

L_00CE:
    WorkSetConst 0x8023, 0
    VMHalt

Route20_Init_Empty:
    VMHalt

Route20_Trigger_HikerChallenge:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 644
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_010D
    ActorCommandExec 0, Route20_Movement_HikerChallenge_Hiker_1
    VMSleep 46
    ActorCommandExec 255, Route20_Movement_HikerChallenge_Player_1
    VMJump L_0134

L_010D:
    VMStackPush 0x8022
    VMStackPushConst 646
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0134
    ActorCommandExec 0, Route20_Movement_HikerChallenge_Hiker_2
    VMSleep 46
    ActorCommandExec 255, Route20_Movement_HikerChallenge_Player_2

L_0134:
    ActorCommandWait
    // "Come on! A kid without a single\nGym Badge continuing on past here?[f000]븁\u0000\nBattle with the Trainers and Pokémon\nin this area, then battle some more![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_ComeKidWithoutSingle_2, 0, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8022
    VMStackPushConst 645
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_015F
    ActorCommandExec 0, Route20_Movement_HikerChallenge_Hiker_3

L_015F:
    ActorCommandExec 255, Route20_Movement_HikerChallenge_Player_3
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Route20_Movement_HikerChallenge_Hiker_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route20_Movement_HikerChallenge_Hiker_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route20_Trigger_HikerJeromeBattle:
    ActorsPauseAll
    ActorCommandExec 0, Route20_Movement_HikerJeromeBattle_Hiker_1
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_01B5
    VMSleep 20
    ActorCommandExec 255, Route20_Movement_HikerJeromeBattle_Player

L_01B5:
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8022
    VMStackPushConst 644
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01E0
    ActorCommandExec 0, Route20_Movement_HikerJeromeBattle_Hiker_2
    ActorCommandWait
    VMJump L_01FD

L_01E0:
    VMStackPush 0x8022
    VMStackPushConst 646
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FD
    ActorCommandExec 0, Route20_Movement_HikerJeromeBattle_Hiker_3
    ActorCommandWait

L_01FD:
    // "Hey! That gleaming thing there\nis the Basic Badge![f000]븁\u0000\nBut don't get a swelled head!\nIt's a rough world out there![f000]븀\u0000\nHere, I'll show you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_HeyGleamingThingThere, 0, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_HIKER_JEROME, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0232
    CallTrainerBattleEnd
    VMJump L_0234

L_0232:
    CallTrainerLose

L_0234:
    // "All right... I'm beat![f000]븁\u0000\nWith dependable Pokémon like that,\neven a kid like you can[f000]븀\u0000\nhold your own against an adult. Yup!"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_AllRightImBeat, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 0, 160, 643, 0, 8, 0
    ActorCommandWait
    ActorCommandExec 0, Route20_Movement_HikerChallenge_Player_1
    ActorCommandWait
    WorkSetConst EVENT_WORK_ROUTE_20_CHEREN_HIKER_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Route20_Movement_HikerJeromeBattle_Hiker_2:
    Move MOVEMENT_WALK_UP_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route20_Movement_HikerJeromeBattle_Hiker_3:
    Move MOVEMENT_WALK_DOWN_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route20_Npc_Hiker:
    ActorsPauseAll
    VMStackPush EVENT_WORK_ROUTE_20_CHEREN_HIKER_STATE
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMJumpIf CMP_STACK, L_02B3
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "All right... I'm beat![f000]븁\u0000\nWith dependable Pokémon like that,\neven a kid like you can[f000]븀\u0000\nhold your own against an adult. Yup!"
    ParentActorMessage MSGFILE_SCRIPT, Route20_Text_AllRightImBeat, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_02C7

L_02B3:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Come on! A kid without a single\nGym Badge continuing on past here?[f000]븁\u0000\nBattle with the Trainers and Pokémon\nin this area, then battle some more!"
    ParentActorMessage MSGFILE_SCRIPT, Route20_Text_ComeKidWithoutSingle, 0, 0
    LastKeyWait
    ActorMessageClose

L_02C7:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route20_Trigger_CherenMeeting:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0000! Wait![f000]븁\u0000"
    InfoMessage Route20_Text_Wait, 2
    MessageWindowCloseAll
    ActorSetGPosition 21, 160, 65535, 650, 1
    ActorSetGPosition 23, 161, 65535, 650, 1
    PlayerGetGPosition 0x8021, 0x8022
    BGMPlay SEQ_BGM_E_CHEREN
    ActorWalkRoute 23, 161, 658, 4, 8, 0
    VMSleep 4
    ActorWalkRoute 21, 160, 658, 4, 8, 0
    VMSleep 8
    ActorCommandExec 255, Route20_Movement_HikerChallenge_Player_2
    ActorCommandWait
    VMStackPush 0x8021
    VMStackPushConst 161
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0359
    ActorWalkRoute 255, 161, 660, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 255, Route20_Movement_HikerChallenge_Player_2
    ActorCommandWait

L_0359:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    // "Cheren: Come with me, you two.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_CherenComeTwo, 23, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 23, Route20_Movement_CherenMeeting_Npc23_1
    VMSleep 16
    ActorCommandExec 255, Route20_Movement_HikerJeromeBattle_Player
    ActorCommandExec 21, Route20_Movement_CherenMeeting_Npc21_1
    ActorCommandWait
    ActorCommandExec 23, Route20_Movement_CherenMeeting_Npc23_2
    VMSleep 4
    ActorCommandExec 21, Route20_Movement_CherenMeeting_Npc21_2
    ActorCommandExec 255, Route20_Movement_CherenMeeting_Npc21_2
    ActorCommandWait
    ActorCommandExec 23, Route20_Movement_CherenMeeting_Npc23_3
    ActorCommandWait
    // "See the dark tall grass here?[f000]븁\u0000\nIt's rare, but sometimes two\nPokémon pop out at the same time.[f000]븁\u0000\nAlso, the Pokémon that hide in\ndark grass are slightly stronger.[f000]븁\u0000\nSo be careful if you walk through.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_SeeDarkTallGrass, 23, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 23, Route20_Movement_HikerChallenge_Player_2
    ActorCommandWait
    // "If you're going to challenge the\nnext Gym, it's the Virbank Gym.[f000]븀\u0000\nThese might help![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_IfYoureGoingChallenge, 23, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 23, Route20_Movement_CherenMeeting_Npc23_4
    ActorCommandWait
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 151
    WorkSet 0x8001, 3
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    ActorCommandExec 23, Route20_Movement_CherenMeeting_Npc23_5
    ActorCommandWait
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    // "Here are some for you, [f000]Ā\u0001\u0001![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_HereSome, 23, 0, 0
    MessageWindowCloseAll
    // "Both of you, do your best![f000]븁\u0000\nIf you need anything,\ncall me on the Xtransceiver.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_BothBestIfNeed, 23, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 23, 161, 653, 1, 8, 0
    VMSleep 16
    ActorCommandExec 21, Route20_Movement_HikerChallenge_Player_2
    ActorCommandExec 255, Route20_Movement_HikerChallenge_Player_2
    ActorCommandWait
    BGMChangeMap
    // "[f000]Ā\u0001\u0001: Cheren sure knows a lot.[f000]븁\u0000\nAnd he fought those\nTeam Plasma thugs, too...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_CherenSureKnowsLot, 21, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 21, Route20_Movement_HikerJeromeBattle_Player
    ActorCommandExec 255, Route20_Movement_HikerChallenge_Hiker_3
    ActorCommandWait
    // "I've decided!\nI'm going to get stronger than him![f000]븁\u0000\nYou should...[f000]븁\u0000\nDo your best! Fill up the Pokédex\nand have my back. Got it?[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_IveDecidedImGoing, 21, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 21, 162, 668, 1, 8, 0
    ActorCommandWait
    ActorDelete 23
    WorkSetConst EVENT_WORK_ROUTE_20_CHEREN_HIKER_STATE, 3
    FlagSet EVENT_FLAG_ROUTE_20_HIDE_CHEREN_PASSERBY
    FlagSet EVENT_FLAG_ASPERTIA_CITY_9_HIDE_GYM_GUIDE
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

Route20_Movement_CherenMeeting_Npc23_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route20_Movement_CherenMeeting_Npc21_1:
    Move MOVEMENT_WALK_DOWN_8F, 2
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Route20_Movement_CherenMeeting_Npc23_3:
    Move MOVEMENT_ANIM_WAIT_END_INIT11_ANIM_WAIT_END, 1
    MoveEnd

Route20_Movement_CherenMeeting_Npc23_2:
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 2
    MoveEnd

Route20_Movement_CherenMeeting_Npc21_2:
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_WALK_RIGHT_8F, 3
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route20_Movement_CherenMeeting_Npc23_5:
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route20_Npc_CherenCheckRoute:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    VMStackPush EVENT_WORK_ROUTE_20_CHEREN_HIKER_STATE
    VMStackPushConst 5
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0531
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "[f000]Ā\u0001\u0001: Help me check Route 20!"
    ParentActorMessage MSGFILE_SCRIPT, Route20_Text_HelpCheckRoute20, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0545

L_0531:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I have to get stronger\nthan Team Plasma!"
    ParentActorMessage MSGFILE_SCRIPT, Route20_Text_HaveGetStrongerThan, 0, 0
    LastKeyWait
    ActorMessageClose

L_0545:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route20_Npc_PlasmaGruntBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    ActorSetGPosition 21, 146, 2, 663, 3
    TrainerBGMPlayPush TRAINER_TEAM_PLASMA_GRUNT_48
    // "Yeesh! I really hate it when\npeople won't let things go![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_YeeshReallyHateWhen, 22, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_48, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0598
    CallTrainerBattleEnd
    VMJump L_059A

L_0598:
    CallTrainerLose

L_059A:
    // "Now that I think about it...[f000]븁\u0000\nIf I run this way, no one can help me!\nI have to head toward the ocean![f000]븁\u0000\nSo, with that in mind...[f000]븁\u0000\nI'm going to flee again!\nGood-bye, Virbank City![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_NowThinkAboutIf, 22, 0, 0
    MessageWindowCloseAll
    PlayerGetDirection 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_05D3
    ActorWalkRoute 22, 155, 653, 1, 4, 0
    VMJump L_05E1

L_05D3:
    ActorWalkRoute 22, 156, 653, 1, 4, 0

L_05E1:
    VMSleep 8
    ActorCommandExec 255, Route20_Movement_HikerChallenge_Player_2
    ActorCommandWait
    FlagReset EVENT_FLAG_0x09fe
    BGMChangeMap
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0630
    ActorWalkRoute 21, 156, 666, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 255, Route20_Movement_HikerJeromeBattle_Player
    ActorCommandExec 21, Route20_Movement_HikerChallenge_Hiker_3
    ActorCommandWait
    VMJump L_06DB

L_0630:
    VMStackPush 0x8020
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_066B
    ActorWalkRoute 21, 155, 667, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 255, Route20_Movement_HikerChallenge_Hiker_3
    ActorCommandExec 21, Route20_Movement_HikerJeromeBattle_Player
    ActorCommandWait
    VMJump L_06DB

L_066B:
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06A6
    ActorWalkRoute 21, 156, 668, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 255, Route20_Movement_HikerJeromeBattle_Player
    ActorCommandExec 21, Route20_Movement_HikerChallenge_Hiker_3
    ActorCommandWait
    VMJump L_06DB

L_06A6:
    VMStackPush 0x8020
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_06DB
    ActorWalkRoute 21, 155, 667, 1, 8, 0
    ActorCommandWait
    ActorCommandExec 255, Route20_Movement_HikerJeromeBattle_Player
    ActorCommandExec 21, Route20_Movement_HikerChallenge_Hiker_3
    ActorCommandWait

L_06DB:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    // "[f000]Ā\u0001\u0001: Well, they're\nreally good at running, anyway...[f000]븁\u0000\nStill, she just said something useful![f000]븁\u0000\nThey must be moving around by boat![f000]븁\u0000\nCastelia City has a big port...\nI wonder if they headed there.[f000]븁\u0000\nOK! Let’s go back to Virbank\nand look for someone who looks like[f000]븀\u0000\nthey know a lot about ships.[f000]븁\u0000\nIf I remember right, there was a place\nto board boats on the docks.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route20_Text_WellTheyreReallyGood, 21, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 21, 155, 654, 1, 8, 1
    VMSleep 8
    ActorCommandExec 255, Route20_Movement_HikerChallenge_Player_2
    ActorCommandWait
    ActorDelete 21
    ActorDelete 22
    FlagSet EVENT_FLAG_ROUTE_20_HIDE_CHEREN
    FlagSet EVENT_FLAG_ROUTE_20_HIDE_PLASMA_GRUNT
    WorkSetConst EVENT_WORK_ROUTE_20_CHEREN_HIKER_STATE, 6
    FlagReset EVENT_FLAG_VIRBANK_CITY_HIDE_ROXIE_PASSERBYS
    WorkSetConst EVENT_WORK_VIRBANK_CITY_STORY_STATE, 7
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route20_Npc_Model14:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Pokémon battles begin\nwhen eyes meet![f000]븀\u0000\nThat's a rule for Trainers!"
    ParentActorMessage MSGFILE_SCRIPT, Route20_Text_PokemonBattlesBeginWhen, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route20_Sign_Route20:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 20"
    MessagePlaceSign Route20_Text_Route20, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route20_Trigger_LeafPile:
    ActorsPauseAll
    CallLeafPileStuck
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

Route20_Movement_CherenMeeting_Npc23_4:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

Route20_Movement_HikerChallenge_Player_3:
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

Route20_Movement_HikerChallenge_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route20_Movement_HikerChallenge_Player_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route20_Movement_HikerChallenge_Hiker_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route20_Movement_HikerJeromeBattle_Player:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

Route20_Movement_HikerJeromeBattle_Hiker_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
