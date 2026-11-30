#include "asm/field_script.inc"
#include "text/script/cave_of_being.h"

    ScriptEntry CaveOfBeing_Trigger_JuniperHint
    ScriptEntry CaveOfBeing_Trigger_LakeTrioAppear
    ScriptEntry CaveOfBeing_Npc_JuniperWaiting
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

CaveOfBeing_Trigger_JuniperHint:
    ActorsPauseAll
    ActorCommandExec 0, CaveOfBeing_Movement_JuniperHint_Npc0_1
    ActorCommandWait
    PlayerGetGPosition 0x8021, 0x8022
    VMStackPush 0x8021
    VMStackPushConst 18
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0061
    WorkSub 0x8022, 1
    ActorWalkRoute 0, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait
    VMJump L_0081

L_0061:
    WorkSub 0x8022, 1
    ActorWalkRoute 0, 0x8021, 0x8022, 1, 8, 1
    ActorCommandWait
    ActorCommandExec 0, CaveOfBeing_Movement_JuniperHint_Npc0_2
    ActorCommandWait

L_0081:
    WordSetPlayerName 0
    // "Professor Juniper: Why, if it isn't\n[f000]Ā\u0001\u0000![f000]븁\u0000\nThat's someone with a Pokédex for you,\nnoticing a place like this![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CaveOfBeing_Text_ProfessorJuniperWhyIf, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 0, CaveOfBeing_Movement_JuniperHint_Npc0_3
    ActorCommandWait
    VMSleep 8
    ActorCommandExec 0, CaveOfBeing_Movement_JuniperHint_Npc0_2
    ActorCommandWait
    // "Still...this space...[f000]븁\u0000\nIt's hard to put into words, but\nit feels full of something..."
    ActorMessage MSGFILE_SCRIPT, CaveOfBeing_Text_StillSpaceItsHard, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    WorkSetConst EVENT_WORK_CAVE_OF_BEING_LAKE_TRIO_STATE, 3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CaveOfBeing_Trigger_LakeTrioAppear:
    ActorsPauseAll
    // "A mysterious presence can be felt!"
    SystemMessage CaveOfBeing_Text_MysteriousPresenceCanFelt, 2
    LastKeyWait
    SystemMessageClose
    FlagReset EVENT_FLAG_CAVE_OF_BEING_HIDE_LAKE_TRIO
    ActorCommandExec 0, CaveOfBeing_Movement_LakeTrioAppear_Npc0
    ActorCommandExec 255, CaveOfBeing_Movement_LakeTrioAppear_Player_1
    ActorCommandWait
    ActorWalkRoute 255, 18, 17, 1, 8, 0
    ActorCommandWait
    ActorWalkRoute 0, 17, 19, 1, 8, 0
    ActorCommandWait
    VMSleep 16
    ActorAdd 2
    ActorMoveLinear 2, 18, 0, 15, 32
    ActorSetGPosition 2, 18, 0, 15, 1
    PVPlay 480, 0
    // "Kyouuuun!"
    InfoMessage CaveOfBeing_Text_Kyouuuun, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    // "Uxie![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CaveOfBeing_Text_Uxie, 0, 0, 0
    MessageWindowCloseAll
    VMSleep 16
    ActorAdd 3
    ActorMoveLinear 3, 16, 0, 17, 32
    ActorSetGPosition 3, 16, 0, 17, 1
    PVPlay 481, 0
    // "Kyauun!"
    InfoMessage CaveOfBeing_Text_Kyauun, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 255, CaveOfBeing_Movement_LakeTrioAppear_Player_2
    VMSleep 3
    ActorCommandExec 0, CaveOfBeing_Movement_LakeTrioAppear_Player_2
    ActorCommandWait
    // "Mesprit...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CaveOfBeing_Text_Mesprit, 0, 0, 0
    MessageWindowCloseAll
    VMSleep 16
    ActorAdd 1
    ActorMoveLinear 1, 20, 0, 17, 32
    ActorSetGPosition 1, 20, 0, 17, 1
    PVPlay 482, 0
    // "Kyuuun!"
    InfoMessage CaveOfBeing_Text_Kyuuun, 2
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 255, CaveOfBeing_Movement_LakeTrioAppear_Player_3
    VMSleep 3
    ActorCommandExec 0, CaveOfBeing_Movement_LakeTrioAppear_Player_3
    ActorCommandWait
    // "And Azelf![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, CaveOfBeing_Text_Azelf, 0, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, CaveOfBeing_Movement_LakeTrioAppear_Npc0
    VMSleep 3
    ActorCommandExec 0, CaveOfBeing_Movement_LakeTrioAppear_Npc0
    ActorCommandWait
    VMSleep 32
    ActorCommandExec 2, CaveOfBeing_Movement_LakeTrioAppear_PokemonUxie_1
    ActorCommandWait
    ActorMoveLinear 2, 19, 0, 20, 16
    ActorCommandExec 2, CaveOfBeing_Movement_LakeTrioAppear_PokemonUxie_2
    ActorCommandWait
    ActorMoveLinear 2, 18, 0, 24, 10
    ActorDelete 2
    // "Uxie went flying off somewhere...[f000]븁\u0000"
    SystemMessage CaveOfBeing_Text_UxieWentFlyingOff, 2
    SystemMessageClose
    VMSleep 8
    ActorCommandExec 3, CaveOfBeing_Movement_LakeTrioAppear_PokemonMesprit
    ActorCommandWait
    ActorMoveLinear 3, 15, 0, 20, 12
    ActorCommandExec 3, CaveOfBeing_Movement_LakeTrioAppear_PokemonUxie_2
    ActorCommandWait
    ActorMoveLinear 3, 18, 0, 24, 12
    ActorDelete 3
    // "Mesprit went flying off somewhere...[f000]븁\u0000"
    SystemMessage CaveOfBeing_Text_MespritWentFlyingOff, 2
    SystemMessageClose
    VMSleep 8
    ActorCommandExec 1, CaveOfBeing_Movement_LakeTrioAppear_PokemonUxie_1
    ActorCommandWait
    ActorMoveLinear 1, 21, 0, 20, 10
    ActorCommandExec 1, CaveOfBeing_Movement_LakeTrioAppear_PokemonUxie_2
    ActorCommandWait
    ActorMoveLinear 1, 18, 0, 24, 12
    ActorDelete 1
    // "Azelf went flying off somewhere...[f000]븁\u0000"
    SystemMessage CaveOfBeing_Text_AzelfWentFlyingOff, 2
    SystemMessageClose
    VMSleep 16
    ActorCommandExec 255, CaveOfBeing_Movement_JuniperHint_Npc0_2
    ActorCommandWait
    WordSetPlayerName 0
    // "Professor Juniper: Those three are\nUxie, Mesprit, and Azelf.[f000]븁\u0000\nThey're thought to be the Pokémon\nthat gave us knowledge, emotion,[f000]븀\u0000\nand willpower.[f000]븁\u0000\nStill, I wonder where those three went...[f000]븁\u0000\nHey, [f000]Ā\u0001\u0000![f000]븁\u0000\nLook all over the Unova region,\nand try to find them!"
    ActorMessage MSGFILE_SCRIPT, CaveOfBeing_Text_ProfessorJuniperThoseThree, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorWalkRoute 0, 18, 27, 1, 8, 1
    ActorCommandWait
    ActorDelete 0
    WorkSetConst EVENT_WORK_CAVE_OF_BEING_LAKE_TRIO_STATE, 4
    WorkSetConst EVENT_WORK_NACRENE_CITY_UXIE_APPEARS_STATE, 1
    WorkSetConst EVENT_WORK_CELESTIAL_TOWER_MESPRIT_APPEARS_STATE, 1
    WorkSetConst EVENT_WORK_ROUTE_23_AZELF_APPEARS_STATE, 1
    FlagSet EVENT_FLAG_CAVE_OF_BEING_HIDE_LAKE_TRIO
    FlagSet EVENT_FLAG_CAVE_OF_BEING_HIDE_JUNIPER
    HollowRivalSetValue 0, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CaveOfBeing_Npc_JuniperWaiting:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Still...this space...[f000]븁\u0000\nIt's hard to put into words, but\nit feels full of something..."
    ParentActorMessage MSGFILE_SCRIPT, CaveOfBeing_Text_StillSpaceItsHard, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

CaveOfBeing_Movement_LakeTrioAppear_Player_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

CaveOfBeing_Movement_LakeTrioAppear_Player_2:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

CaveOfBeing_Movement_LakeTrioAppear_Npc0:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

CaveOfBeing_Movement_JuniperHint_Npc0_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

CaveOfBeing_Movement_LakeTrioAppear_Player_1:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

CaveOfBeing_Movement_JuniperHint_Npc0_3:
    Move MOVEMENT_WAIT_8F, 1
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WAIT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

CaveOfBeing_Movement_JuniperHint_Npc0_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

CaveOfBeing_Movement_LakeTrioAppear_PokemonUxie_2:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

CaveOfBeing_Movement_LakeTrioAppear_PokemonMesprit:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

CaveOfBeing_Movement_LakeTrioAppear_PokemonUxie_1:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd
