#include "asm/field_script.inc"
#include "text/script/plasma_frigate_6.h"

    ScriptEntry PlasmaFrigate6_Trigger_WarpPad
    ScriptEntry PlasmaFrigate6_Init_Empty
    ScriptEntry PlasmaFrigate6_Init_SetPosition
    ScriptEntry PlasmaFrigate6_Init_EmptySecond
    ScriptEntry PlasmaFrigate6_Init_ShadowTriadScene
    ScriptEntry PlasmaFrigate6_Npc_ShadowTriadA
    ScriptEntry PlasmaFrigate6_Npc_ShadowTriadBattle
    ScriptEntry PlasmaFrigate6_Npc_ShadowTriadMultiBattle
    ScriptEntry PlasmaFrigate6_Npc_Cheren
    ScriptEntry PlasmaFrigate6_Npc_PokemonCry
    ScriptEntry PlasmaFrigate6_Trigger_ShadowTriad
    ScriptEntry PlasmaFrigate6_Bg_MapMonitor
    ScriptEntry PlasmaFrigate6_Bg_DataMonitor
    ScriptEntry PlasmaFrigate6_Bg_VoicesMonitor
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0

PlasmaFrigate6_Init_Empty:
    VMHalt

PlasmaFrigate6_Init_SetPosition:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMStackPushFlag EVENT_FLAG_PLASMA_FRIGATE_6_HIDE_CHEREN
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0089
    ActorSetGPosition 0, 8, 0, 6, 3
    VMJump L_00B8

L_0089:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE
    VMStackPushConst 2
    VMStackCmp CMP_GE
    VMStackPushFlag EVENT_FLAG_PLASMA_FRIGATE_6_HIDE_CHEREN
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00B8
    ActorSetGPosition 0, 8, 0, 6, 3

L_00B8:
    VMHalt

PlasmaFrigate6_Init_EmptySecond:
    VMHalt

PlasmaFrigate6_Init_ShadowTriadScene:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_6_HIDE_SHADOW_TRIAD
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_6_HIDE_CHEREN
    ActorWalkRoute 255, 11, 8, 1, 8, 0
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0xb8000, 0, 0x34000, 80
    EvCameraWait
    // "???: That blasted Colress![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_BlastedColress, 4, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 4, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_1
    ActorCommandWait
    ActorCommandExec 4, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_2
    VMSleep 24
    SEPlay SEQ_SE_SW_GHETSIS_STICK_01
    SEWait
    ActorCommandWait
    // "The fool is far too committed\nto pure science.[f000]븁\u0000\nThis is how he repays me for\nmaking him the boss of Team Plasma?[f000]븁\u0000\nHow dare he put his personal\nintellectual curiosity before our[f000]븀\u0000\nultimate mission of conquering Unova![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_FoolFarTooCommitted, 4, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 4, 12, 2, 0, 16, 0
    ActorCommandWait
    // "How fortunate for you![f000]븁\u0000\nFew get to be the sole audience member\nfor one of my speeches.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_HowFortunateFewGet, 4, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 4, 12, 3, 0, 16, 0
    ActorCommandWait
    // "Team Plasma will use its\nknowledge and technology[f000]븀\u0000\nto take Kyurem's true[f000]븀\u0000\npower to its absolute limit[f000]븀\u0000\nand freeze the Unova region.[f000]븁\u0000\nThe terrified people and Pokémon\nwill bow at Team Plasma's...no...[f000]븀\u0000\nat MY feet![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_TeamPlasmaWillUse, 4, 0, 0
    MessageWindowCloseAll
    ActorWalkRoute 4, 13, 5, 0, 16, 0
    ActorCommandWait
    ActorCommandExec 4, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_2
    VMSleep 24
    SEPlay SEQ_SE_SW_GHETSIS_STICK_01
    SEWait
    ActorCommandWait
    // "Kyurem is an empty being.[f000]븁\u0000\nThe remnants of a certain Pokémon\nwhen it split into Reshiram and[f000]븀\u0000\nZekrom...[f000]븁\u0000\nMy desire is absolute rule of Unova![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_KyuremEmptyBeingRemnants, 4, 0, 0
    MessageWindowCloseAll
    EvCameraMoveToDefault 60
    ActorWalkRoute 4, 13, 7, 0, 16, 0
    VMSleep 40
    ActorCommandExec 255, PlasmaFrigate6_Movement_ShadowTriadScene_Player_1
    ActorCommandWait
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    // "That's right! Kyurem will be the vessel\ninto which my desires will be poured![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ThatsRightKyuremWill, 4, 0, 0
    MessageWindowCloseAll
    ActorAdd 1
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_ACTIVE
    ActorCommandExec 1, PlasmaFrigate6_Movement_ShadowTriadScene_Npc1
    BGMChangeMap
    ActorCommandWait
    ActorCommandExec 1, PlasmaFrigate6_Movement_ShadowTriadScene_Player_1
    ActorCommandExec 4, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_3
    ActorCommandExec 255, PlasmaFrigate6_Movement_ShadowTriadScene_Player_2
    ActorCommandWait
    // "Shadow Triad: Lord Ghetsis.\nKyurem has been transferred![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadLordGhetsis, 1, 0, 0
    MessageWindowCloseAll
    // "Ghetsis: It's finally here![f000]븁\u0000\nThe wonderful era in which\nI am the absolute ruler of Unova[f000]븀\u0000\nhas finally arrived![f000]븁\u0000\nI'll let you take care of this![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_GhetsisItsFinallyHere, 4, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 4, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_4
    VMSleep 26
    ActorCommandExec 1, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_1
    ActorCommandExec 255, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_1
    ActorCommandWait
    SEPlay SEQ_SE_KAIDAN
    ActorDelete 4
    SEWait
    ActorAdd 0
    ActorCommandExec 0, PlasmaFrigate6_Movement_ShadowTriadScene_Npc0_1
    ActorCommandWait
    ActorCommandExec 1, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_3
    ActorCommandExec 255, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_3
    ActorCommandWait
    // "[f000]Ā\u0001\u0001: Wait...\nYou're one of the Shadow Triad, right?[f000]븁\u0000\nTell me about the Purrloin\nthat was stolen in Aspertia.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_WaitYoureOneShadow, 0, 0, 0
    MessageWindowCloseAll
    // "Shadow Triad: Very well...[f000]븁\u0000\nThis might be it.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadVeryWell, 1, 0, 0
    MessageWindowCloseAll
    ActorAdd 2
    PVPlay 510, 0
    // "Grrooowwwl!"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_Grrooowwwl, 2, 0, 0
    PVWait
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate6_Movement_ShadowTriadScene_Npc0_2
    ActorCommandWait
    // "Shadow Triad: I stole this Pokémon\nfive years ago in Aspertia.[f000]븁\u0000\nSo it seems likely that it is the\nPokémon you're talking about.[f000]븁\u0000\nBut now, it only listens to my commands.[f000]븁\u0000\nSuch is the fate of Pokémon\nthat are trapped in Poké Balls![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadStolePokemon, 1, 0, 0
    MessageWindowCloseAll
    // "[f000]Ā\u0001\u0001: Wh-what?[f000]븁\u0000\nDon't mess with me...\nThat's someone else's Pokémon![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_WhWhatDontMess, 0, 0, 0
    MessageWindowCloseAll
    // "Shadow Triad: Ah...\nI feel sorry for Pokémon.[f000]븁\u0000\nThey're ruled by Poké Balls\nand the whims of their Trainers...[f000]븁\u0000\nLord Ghetsis spoke of\nPokémon liberation two years ago[f000]븀\u0000\nsimply for his own ambitions, but...[f000]븁\u0000\nIf his plans had succeeded, many Pokémon\nwould have been saved.[f000]븁\u0000\nThis Liepard--well, you knew it as a\nPurrloin--if it had been released,[f000]븀\u0000\nit might have returned to you.[f000]븁\u0000\nWell then...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadAhFeel, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 1, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_1
    ActorCommandExec 255, PlasmaFrigate6_Movement_ShadowTriadScene_Player_2
    ActorCommandWait
    // "You there!\nI won't let you interfere with[f000]븀\u0000\nLord Ghetsis's plans![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ThereWontLetInterfere, 1, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_SHADOW, 0, 0
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0319
    CallTrainerBattleEnd
    VMJump L_0327

L_0319:
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_6_HIDE_SHADOW_TRIAD
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_6_HIDE_CHEREN
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_ACTIVE
    CallTrainerLose

L_0327:
    ActorAdd 5
    ActorAdd 3
    ActorCommandExec 5, PlasmaFrigate6_Movement_ShadowTriadScene_Npc1
    ActorCommandExec 3, PlasmaFrigate6_Movement_ShadowTriadScene_Npc1
    ActorCommandWait
    // "Shadow Triad: You're not done yet..."
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadYoureNot, 5, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_6_HIDE_GHETSIS_SCENE
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE, 2
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_BATTLE_STATE, 1
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_10_HIDE_ZINZOLIN
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_13_HIDE_ZINZOLIN
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_11_HIDE_GRUNTS_AND_CHEREN
    FlagSet EVENT_FLAG_0x038d
    VMHalt
    .balign 4, 0

PlasmaFrigate6_Movement_ShadowTriadScene_Npc0_1:
    Move MOVEMENT_CLEAR_HIDDEN_FLAG, 1
    Move MOVEMENT_WALK_UP_4F, 3
    Move MOVEMENT_STAY_WALK_RIGHT_4F, 1
    MoveEnd

PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_4:
    Move MOVEMENT_WALK_DOWN_8F, 3
    Move MOVEMENT_WALK_LEFT_8F, 2
    Move MOVEMENT_WALK_DOWN_8F, 3
    MoveEnd

PlasmaFrigate6_Npc_ShadowTriadA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Shadow Triad: Can you defeat\nall three of us?"
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadCanDefeat, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate6_Npc_ShadowTriadBattle:
    ActorsPauseAll
    TrainerFlagGet TRAINER_TEAM_PLASMA_SHADOW_2, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0430
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Shadow Triad: I have no problem\nwith you, but this is for Lord Ghetsis![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadHaveNo, 5, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_SHADOW_2, 0, 0
    VMCall L_08C0
    // "Shadow Triad: Even if I lose,\nLord Ghetsis simply has to win..."
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadEvenIf, 5, 0, 0
    WorkAdd EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE, 1
    TrainerFlagSet TRAINER_TEAM_PLASMA_SHADOW_2
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0426
    MessageWaitAdvance
    MessageWindowCloseAll
    VMCall L_04E4
    VMJump L_042A

L_0426:
    LastKeyWait
    MessageWindowCloseAll

L_042A:
    VMJump L_0444

L_0430:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Shadow Triad: Even if I lose,\nLord Ghetsis simply has to win..."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadEvenIf, 0, 0
    LastKeyWait
    ActorMessageClose

L_0444:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate6_Npc_ShadowTriadMultiBattle:
    ActorsPauseAll
    TrainerFlagGet TRAINER_TEAM_PLASMA_SHADOW_3, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04CA
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Shadow Triad: We swore to be loyal\nto Lord Ghetsis since he saved us![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadWeSwore, 3, 0, 0
    MessageWindowCloseAll
    CallTrainerBattle TRAINER_TEAM_PLASMA_SHADOW_3, 0, 0
    VMCall L_08C0
    // "Shadow Triad: Listen well![f000]븁\u0000\nThe only thing we want is\nthe world Lord Ghetsis desires!"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadListenWell, 3, 0, 0
    WorkAdd EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE, 1
    TrainerFlagSet TRAINER_TEAM_PLASMA_SHADOW_3
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE
    VMStackPushConst 4
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_04C0
    MessageWaitAdvance
    MessageWindowCloseAll
    VMCall L_04E4
    VMJump L_04C4

L_04C0:
    LastKeyWait
    MessageWindowCloseAll

L_04C4:
    VMJump L_04DE

L_04CA:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Shadow Triad: Even if I lose,\nLord Ghetsis simply has to win..."
    ParentActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadEvenIf, 0, 0
    LastKeyWait
    ActorMessageClose

L_04DE:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_04E4:
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    PlayerGetGPosition 0x8022, 0x8023
    PlayerGetDirection 0x8021
    VMStackPush 0x8022
    VMStackPushConst 13
    VMStackCmp CMP_GE
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_NE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0525
    ActorCommandExec 255, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_3
    VMJump L_0540

L_0525:
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0540
    ActorCommandExec 255, PlasmaFrigate6_Movement_ShadowTriadScene_Player_2

L_0540:
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x9e000, 0, 0x68000, 32
    EvCameraWait
    ActorCommandWait
    // "Shadow Triad: No matter...[f000]븁\u0000\nThe only thing you can do is\nwatch Lord Ghetsis use Kyurem[f000]븀\u0000\nto freeze Unova solid. That's all...[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadNoMatter, 1, 0, 0
    ActorCommandExec 1, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_3
    ActorCommandWait
    // "You...\nI'll return this Pokémon to you.[f000]븁\u0000\nConsidering what Lord Ghetsis\nis about to do,[f000]븀\u0000\nI have no further need of it.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_IllReturnPokemonConsidering, 1, 0, 0
    MessageWindowCloseAll
    FlagReset EVENT_FLAG_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_ACTIVE
    ActorCommandExec 1, PlasmaFrigate6_Movement_ShadowTriadMultiBattle_Npc1
    ActorCommandExec 5, PlasmaFrigate6_Movement_ShadowTriadMultiBattle_Npc1
    ActorCommandExec 3, PlasmaFrigate6_Movement_ShadowTriadMultiBattle_Npc1
    ActorCommandWait
    BGMChangeMap
    ActorDelete 1
    ActorDelete 5
    ActorDelete 3
    PlayerGetDirection 0x8021
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_05D1
    ActorCommandExec 255, PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_3
    ActorCommandWait

L_05D1:
    // "[f000]Ā\u0001\u0001: ...[f000]븁\u0000\n...[f000]븁\u0000\nHey...\n[f000]Ā\u0001\u0000...[f000]븁\u0000\nIf we let Team Plasma\ndo whatever they want...[f000]븁\u0000\nThere'll be more sad Pokémon\nlike Purrloin and Kyurem..."
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_HeyIfWeLet, 0, 0, 0
    MessageWaitAdvance
    MessageWindowCloseAll
    EvCameraMoveToDefault 32
    EvCameraWait
    EvCameraRebind
    EvCameraEnd
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_BATTLE_STATE, 2
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_6_HIDE_SHADOW_TRIAD
    FlagSet EVENT_FLAG_ROUTE_21_HIDE_CHEREN
    VMReturn

PlasmaFrigate6_Npc_Cheren:
    ActorsPauseAll
    WordSetPlayerName 0
    WordSetLoadRivalName 1
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE
    VMStackPushConst 4
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_065D
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "[f000]Ā\u0001\u0001: Sorry...[f000]븁\u0000\nThis situation is messing with my head...\nI just don't know what to do...[f000]븁\u0000\nI finally found my sister's Pokémon,\nbut now it's glaring at me...[f000]븁\u0000\nWhy?!"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_SorrySituationMessingHead, 0, 0, 0
    PlayerGetDirection 0x8021
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0649
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_0657

L_0649:
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate6_Movement_ShadowTriadScene_Player_1
    ActorCommandWait

L_0657:
    VMJump L_069E

L_065D:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "[f000]Ā\u0001\u0001: ...[f000]븁\u0000\n...[f000]븁\u0000\nHey...\n[f000]Ā\u0001\u0000...[f000]븁\u0000\nIf we let Team Plasma\ndo whatever they want...[f000]븁\u0000\nThere'll be more sad Pokémon\nlike Purrloin and Kyurem..."
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_HeyIfWeLet, 0, 0, 0
    PlayerGetDirection 0x8021
    VMStackPush 0x8021
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0690
    LastKeyWait
    MessageWindowCloseAll
    VMJump L_069E

L_0690:
    MessageWaitAdvance
    MessageWindowCloseAll
    ActorCommandExec 0, PlasmaFrigate6_Movement_ShadowTriadScene_Player_1
    ActorCommandWait

L_069E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate6_Npc_PokemonCry:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    PVPlay 510, 0
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE
    VMStackPushConst 4
    VMStackCmp CMP_LT
    VMJumpIf CMP_STACK, L_06D5
    // "Grrooowwwl!"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_Grrooowwwl, 2, 0, 0
    VMJump L_06E1

L_06D5:
    // "Grrrrrr..."
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_Grrrrrr, 2, 0, 0

L_06E1:
    PVWait
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate6_Trigger_ShadowTriad:
    ActorsPauseAll
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush 0x8022
    VMStackPushConst 10
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0716
    ActorCommandExec 5, PlasmaFrigate6_Movement_ShadowTriad_Npc5_1
    VMJump L_071E

L_0716:
    ActorCommandExec 5, PlasmaFrigate6_Movement_ShadowTriad_Npc5_2

L_071E:
    VMSleep 46
    ActorCommandExec 255, PlasmaFrigate6_Movement_ShadowTriad_Player
    ActorCommandWait
    // "Shadow Triad: If you want to go any\nfurther, you'll have to get past us.[f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PlasmaFrigate6_Text_ShadowTriadIfWant, 5, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8022
    VMStackPushConst 10
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_075B
    ActorCommandExec 5, PlasmaFrigate6_Movement_ShadowTriad_Npc5_3
    VMJump L_0763

L_075B:
    ActorCommandExec 5, PlasmaFrigate6_Movement_ShadowTriad_Npc5_4

L_0763:
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate6_Movement_ShadowTriad_Npc5_1:
    Move MOVEMENT_STAY_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_WALK_UP_4F, 1
    MoveEnd

PlasmaFrigate6_Movement_ShadowTriad_Npc5_2:
    Move MOVEMENT_STAY_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_WALK_UP_4F, 1
    MoveEnd

PlasmaFrigate6_Movement_ShadowTriad_Npc5_3:
    Move MOVEMENT_WALK_RIGHT_4F, 1
    Move MOVEMENT_STAY_WALK_UP_4F, 1
    MoveEnd

PlasmaFrigate6_Movement_ShadowTriad_Npc5_4:
    Move MOVEMENT_WALK_LEFT_4F, 1
    Move MOVEMENT_STAY_WALK_UP_4F, 1
    MoveEnd

PlasmaFrigate6_Movement_ShadowTriad_Player:
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_SET_ANIM_PAUSE_FLAG, 1
    Move MOVEMENT_WALK_UP_4F, 1
    Move MOVEMENT_CLEAR_ANIM_PAUSE_FLAG, 1
    MoveEnd

PlasmaFrigate6_Trigger_WarpPad:
    ActorsPauseAll
    GameGetVersion 0x8020
    PlayerGetDirection 0x8021
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_07F5
    MapChangeWarpPad ZONE_PLASMA_FRIGATE_10, 4, 10, 32801
    VMJump L_07FF

L_07F5:
    MapChangeWarpPad ZONE_PLASMA_FRIGATE_13, 4, 10, 32801

L_07FF:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate6_Bg_MapMonitor:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0829
    // "A map of the Unova region\nis being displayed."
    InfoMessage PlasmaFrigate6_Text_MapUnovaRegionBeing, 2
    VMJump L_082E

L_0829:
    // "The monitor is showing static..."
    InfoMessage PlasmaFrigate6_Text_MonitorShowingStatic, 2

L_082E:
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate6_Bg_DataMonitor:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_085C
    // "Data about the ship\nis being displayed."
    InfoMessage PlasmaFrigate6_Text_DataAboutShipBeing, 2
    VMJump L_0861

L_085C:
    // "The monitor is showing static..."
    InfoMessage PlasmaFrigate6_Text_MonitorShowingStatic, 2

L_0861:
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate6_Bg_VoicesMonitor:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_088F
    // "The monitor is showing static...[f000]븁\u0000\nThe voices of Team Plasma members\nwho should be in the ship can be heard."
    InfoMessage PlasmaFrigate6_Text_MonitorShowingStaticVoices, 2
    VMJump L_0894

L_088F:
    // "The monitor is showing static..."
    InfoMessage PlasmaFrigate6_Text_MonitorShowingStatic, 2

L_0894:
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_2:
    Move MOVEMENT_FACE_DOWN, 1
    Move MOVEMENT_ANIM_WAIT_END_INIT10_SE, 1
    MoveEnd

PlasmaFrigate6_Movement_ShadowTriadScene_Npc1:
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END_STOP, 1
    MoveEnd

PlasmaFrigate6_Movement_ShadowTriadMultiBattle_Npc1:
    Move MOVEMENT_ANIM_WAIT_END_INIT12_ANIM_WAIT_END, 1
    Move MOVEMENT_SET_FACE_DIRECTION_LOCK_FLAG, 1
    MoveEnd

L_08C0:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0939
    PlayerGetGPosition 0x8022, 0x8023
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 13
    VMStackCmp CMP_GE
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0912
    ActorSetGPosition 1, 11, 0, 6, 3
    VMJump L_0931

L_0912:
    VMStackPush EVENT_WORK_PLASMA_FRIGATE_6_SHADOW_TRIAD_SCENE_STATE
    VMStackPushConst 3
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0931
    ActorSetGPosition 1, 11, 0, 6, 1

L_0931:
    CallTrainerBattleEnd
    VMJump L_093B

L_0939:
    CallTrainerLose

L_093B:
    VMReturn
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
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

PlasmaFrigate6_Movement_ShadowTriadScene_Player_2:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd

PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_1:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PlasmaFrigate6_Movement_ShadowTriadScene_Npc4_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PlasmaFrigate6_Movement_ShadowTriadScene_Player_1:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PlasmaFrigate6_Movement_ShadowTriadScene_Npc0_2:
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_32F_40F, 1
    MoveEnd
