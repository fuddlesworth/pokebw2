#include "asm/field_script.inc"
#include "text/script/route_1.h"

    ScriptEntry Route1_Sign_Route1
    ScriptEntry Route1_Sign_Route1Second
    ScriptEntry Route1_Sign_TrainerTips
    ScriptEntry Route1_Npc_Model14
    ScriptEntry Route1_Npc_Model18TwoYearsAgo
    ScriptEntry Route1_Npc_Fisherman
    ScriptEntry Route1_Trigger_BiancaBattle
    ScriptEntry Route1_Init_MemoryLink
    ScriptEntry Route1_Init_Empty
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

Route1_Init_Empty:
    VMCall L_0081
    VMHalt

Route1_Init_MemoryLink:
    MemoryLinkCheckFlag 0, 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0079
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0079
    VMStackPush EVENT_WORK_ROUTE_1_BIANCA_BATTLE_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0079
    WorkSetConst EVENT_WORK_ROUTE_1_BIANCA_BATTLE_STATE, 1

L_0079:
    VMCall L_0081
    VMHalt

L_0081:
    MemoryLinkCheckFlag 0, EVENT_WORK_LOCAL_0F
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00A0
    WorkSetConst EVENT_WORK_ROUTE_1_BIANCA_BATTLE_STATE, 0

L_00A0:
    VMReturn

Route1_Sign_Route1:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 1"
    MessagePlaceSign Route1_Text_Route1, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route1_Sign_Route1Second:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Route 1"
    MessagePlaceSign Route1_Text_Route1_2, 3
    MessagePlaceSignClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route1_Sign_TrainerTips:
    ActorsPauseAll
    FunfestMissionBroadcast 17, 0
    SEPlay SEQ_SE_MESSAGE
    // "Trainer Tips![f000]븁\u0000\n\nMake an effort to talk to all the\npeople you meet during your journey![f000]븁\u0000\nChances are they will have something\nuseful to tell you."
    MessagePlaceSign Route1_Text_TrainerTipsMakeEffort, 0
    MessagePlaceSignClose
    FlagSet EVENT_FLAG_READ_TRAINER_TIPS_ROUTE_1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route1_Npc_Model14:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 17
    WorkSet 0x8001, 1
    WorkSet 0x8002, 425
    WorkSet 0x8003, 0
    WorkSet 0x8004, 1
    WorkSet 0x8005, 1
    RTGetTextFile 0x8006
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpaceFlag)
    VMStackPop 0x8006
    VMStackPop 0x8005
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route1_Npc_Model18TwoYearsAgo:
    ActorsPauseAll
    MemoryLinkCheckFlag 0, 0x8020
    VMStackPush 0x8020
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_019B
    WordSetMemoryLinkPlayerName 0, 0
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Two years ago, [f000]Ā\u0001\u0000, a Trainer\nfrom Nuvema did some amazing things,[f000]븀\u0000\nincluding battling Team Plasma[f000]븀\u0000\nand saving Unova![f000]븁\u0000\nI was the one who told that Trainer that\nwild Pokémon are hiding in the tall grass.[f000]븁\u0000\nAnd that you can battle\nor capture wild Pokémon there![f000]븁\u0000\nSo, you could say that I'm one\nof the people who saved Unova, too!"
    ParentActorMessage MSGFILE_SCRIPT, Route1_Text_TwoYearsAgoTrainer_2, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_01AF

L_019B:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Two years ago, a Trainer from Nuvema\ndid some amazing things, including[f000]븀\u0000\nbattling Team Plasma and saving Unova![f000]븁\u0000\nI was the one who told that Trainer that\nwild Pokémon are hiding in the tall grass.[f000]븁\u0000\nAnd that you can battle\nor capture wild Pokémon there![f000]븁\u0000\nSo, you could say that I'm one\nof the people who saved Unova, too!"
    ParentActorMessage MSGFILE_SCRIPT, Route1_Text_TwoYearsAgoTrainer, 0, 0
    LastKeyWait
    ActorMessageClose

L_01AF:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route1_Npc_Fisherman:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I'd like to land all of the\nPokémon beyond here, too!"
    ParentActorMessage MSGFILE_SCRIPT, Route1_Text_IdLikeLandAll, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

Route1_Trigger_BiancaBattle:
    ActorsPauseAll
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    ActorNew 788, 721, 1, 251, 249, 0
    TrainerCardGetSex 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_0204
    VMJump L_020F

L_0204:
    // "Bianca: Heeey![f000]븁\u0000"
    InfoMessage Route1_Text_BiancaHeeey, 1
    VMJump L_022D

L_020F:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_0222
    VMJump L_022D

L_0222:
    // "Bianca: Hi there![f000]븁\u0000"
    InfoMessage Route1_Text_BiancaHiThere, 1
    VMJump L_022D

L_022D:
    InfoMessageClose
    BGMPlay SEQ_BGM_E_BERU
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_1
    ActorCommandWait
    ActorGetGPosition 255, 0x8021, 0x8022
    PlayerGetDirection 0x8010
    ActorWalkRoute 251, 788, 730, 1, 8, 1
    WorkCmpConst 0x8021, 786
    VMJumpIf CMP_EQ, L_026A
    VMJump L_0299

L_026A:
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_028B
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_2
    VMJump L_0293

L_028B:
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_3

L_0293:
    VMJump L_03E3

L_0299:
    WorkCmpConst 0x8021, 787
    VMJumpIf CMP_EQ, L_02AC
    VMJump L_02DB

L_02AC:
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_02CD
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_4
    VMJump L_02D5

L_02CD:
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_5

L_02D5:
    VMJump L_03E3

L_02DB:
    WorkCmpConst 0x8021, 788
    VMJumpIf CMP_EQ, L_02EE
    VMJump L_031D

L_02EE:
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_030F
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_6
    VMJump L_0317

L_030F:
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_7

L_0317:
    VMJump L_03E3

L_031D:
    WorkCmpConst 0x8021, 789
    VMJumpIf CMP_EQ, L_0330
    VMJump L_035F

L_0330:
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0351
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_8
    VMJump L_0359

L_0351:
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_9

L_0359:
    VMJump L_03E3

L_035F:
    WorkCmpConst 0x8021, 790
    VMJumpIf CMP_EQ, L_0372
    VMJump L_03A1

L_0372:
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0393
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_10
    VMJump L_039B

L_0393:
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_11

L_039B:
    VMJump L_03E3

L_03A1:
    WorkCmpConst 0x8021, 791
    VMJumpIf CMP_EQ, L_03B4
    VMJump L_03E3

L_03B4:
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_03D5
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_12
    VMJump L_03DD

L_03D5:
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_13

L_03DD:
    VMJump L_03E3

L_03E3:
    ActorCommandWait
    ActorCommandExec 251, Route1_Movement_BiancaBattle_Npc251_1
    ActorCommandWait
    // "I have fond memories of this place...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route1_Text_HaveFondMemoriesPlace, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 251, Route1_Movement_BiancaBattle_Npc251_2
    ActorCommandWait
    WordSetMemoryLinkPlayerName 0, 1
    // "One day...[f000]븁\u0000\n[f000]Ā\u0001\u0001, Cheren, and I\nall gathered right here and took[f000]븀\u0000\nthe first step of our adventure.[f000]븁\u0000\nIt's a very special spot.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route1_Text_OneDayCherenAll, 251, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 251, 789, 731, 1, 8, 0
    VMSleep 15
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_14
    ActorCommandWait
    WordSetMemoryLinkPlayerName 0, 1
    ActorCommandExec 251, Route1_Movement_BiancaBattle_Npc251_3
    ActorCommandWait
    // "Bianca: Hey, [f000]Ā\u0001\u0001![f000]븁\u0000\nLet's all take our first step\non Route 1 together![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route1_Text_BiancaHeyLetsAll, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_6
    ActorCommandExec 251, Route1_Movement_BiancaBattle_Player_6
    ActorCommandWait
    // "One, two![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route1_Text_OneTwo, 251, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_15
    ActorCommandExec 251, Route1_Movement_BiancaBattle_Player_15
    ActorCommandWait
    VMSleep 30
    ActorCommandExec 251, Route1_Movement_BiancaBattle_Npc251_3
    VMSleep 10
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_14
    ActorCommandWait
    WordSetMemoryLinkPlayerName 0, 1
    // "Ha ha! That's what I said.[f000]븁\u0000\nHey, while we're here,\nhave a Pokémon battle with me![f000]븁\u0000\nTalking about [f000]Ā\u0001\u0001 put me\nin the mood for a Pokémon battle![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route1_Text_HaHaThatsWhat, 251, 0, 0
    MessageWindowCloseAll
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    MemoryLinkGetVar 0, 0x8023
    WorkCmpConst 0x8023, 0
    VMJumpIf CMP_EQ, L_04DA
    VMJump L_04E6

L_04DA:
    WorkSetConst 0x8024, 706
    VMJump L_0524

L_04E6:
    WorkCmpConst 0x8023, 1
    VMJumpIf CMP_EQ, L_04F9
    VMJump L_0505

L_04F9:
    WorkSetConst 0x8024, 707
    VMJump L_0524

L_0505:
    WorkCmpConst 0x8023, 2
    VMJumpIf CMP_EQ, L_0518
    VMJump L_0524

L_0518:
    WorkSetConst 0x8024, 708
    VMJump L_0524

L_0524:
    CallTrainerBattle 0x8024, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_054B
    CallTrainerBattleEnd
    VMJump L_054D

L_054B:
    CallTrainerLose

L_054D:
    WordSetMemoryLinkPlayerName 0, 1
    // "Tee-hee! You're so tough!\nYou're just like [f000]Ā\u0001\u0001![f000]븁\u0000\nOK![f000]븁\u0000\nI just have to remember what\nI felt like back then and work hard, too![f000]븁\u0000\nThanks!\nSee you![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, Route1_Text_TeeHeeYoureTough, 251, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 251, 789, 721, 4, 8, 1
    VMSleep 20
    ActorCommandExec 255, Route1_Movement_BiancaBattle_Player_6
    ActorCommandWait
    ActorDelete 251
    BGMChangeMap
    WorkSetConst EVENT_WORK_ROUTE_1_BIANCA_BATTLE_STATE, 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_15:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_LEFT_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_7:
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

Route1_Movement_BiancaBattle_Player_6:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Npc251_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Npc251_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_14:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    FinishAllEvents
    VMNop2
    PokemonPartyGetSpecies 0, 49
    VMNop2
    PokemonPartyGetSpecies 0, 50
    VMNop2
    PokemonPartyGetSpecies 0, 51
    VMNop2
    PokemonPartyGetSpecies 0, 49
    VMHalt
    .byte 0xfe
    .balign 4, 0

Route1_Movement_BiancaBattle_Player_1:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd

Route1_Movement_BiancaBattle_Npc251_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_RISE_INIT, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_3:
    Move MOVEMENT_RISE_INIT, 1
    Move MOVEMENT_WALK_RIGHT_8F, 2
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_4:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_RISE_INIT, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_5:
    Move MOVEMENT_RISE_INIT, 1
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_8:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_RISE_INIT, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_9:
    Move MOVEMENT_RISE_INIT, 1
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_10:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_RISE_INIT, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_11:
    Move MOVEMENT_RISE_INIT, 1
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_12:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    Move MOVEMENT_RISE_INIT, 1
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

Route1_Movement_BiancaBattle_Player_13:
    Move MOVEMENT_RISE_INIT, 1
    Move MOVEMENT_WALK_LEFT_8F, 3
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 10
    MoveEnd
