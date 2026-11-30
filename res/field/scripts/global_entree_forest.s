#include "asm/field_script.inc"
#include "text/script/global_entree_forest.h"

    ScriptEntry EntreeForest_Global_PokemonTalk
    ScriptEntry EntreeForest_Global_EmptyA
    ScriptEntry EntreeForest_Global_InitSpawnPokemon
    ScriptEntry EntreeForest_Global_EmptyB
    ScriptEntry EntreeForest_Global_TriggerChangeMapA
    ScriptEntry EntreeForest_Global_TriggerChangeMapB
    ScriptEntry EntreeForest_Global_TriggerChangeMapC
    ScriptEntry EntreeForest_Global_TriggerChangeMapD
    ScriptEntriesEnd

EntreeForest_Global_EmptyA:
    VMHalt

EntreeForest_Global_InitSpawnPokemon:
    EntreeForestSpawnAllPkm
    VMHalt

EntreeForest_Global_EmptyB:
    VMHalt

EntreeForest_Global_PokemonTalk:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    VMCall L_003E
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_003E:
    EntreeForestGetInfo 0, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0069
    WordSetLoadEntreeForestPkmName 0x8011, 0
    // "[f000]ā\u0001\u0000 is\nmoving around energetically!"
    SystemMessage GlobalEntreeForest_Text_MovingAroundEnergetically, 0
    LastKeyWait
    SystemMessageClose
    VMReturn

L_0069:
    PokemonPartyGetCount 0x8010, 5
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B2
    BoxGetCount 0x8010, 5
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00B2
    WordSetLoadEntreeForestPkmName 0x8011, 0
    WordSetPlayerName 1
    // "[f000]ā\u0001\u0000 looks happy\nto meet [f000]Ā\u0001\u0001![f000]븁\u0000"
    SystemMessage GlobalEntreeForest_Text_LooksHappyMeet, 0
    VMCall L_011F
    VMReturn

L_00B2:
    WordSetLoadEntreeForestPkmName 0x8011, 0
    WordSetPlayerName 1
    // "[f000]ā\u0001\u0000 seems to want\nto join [f000]Ā\u0001\u0001's party...[f000]븁\u0000"
    SystemMessage GlobalEntreeForest_Text_SeemsWantJoinS, 2
    // "Would you like to add\nthe Pokémon to your party?"
    SystemMessage GlobalEntreeForest_Text_WouldLikeAddPokemon, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0117
    EntreeForestStartBattle 0x8011, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0113
    RecordAdd 46, 1
    EntreeForestRemovePkm 0x8011
    ActorDelete 0x8011
    CallWildBattleEnd
    MapChangeEntreeForest 9
    VMJump L_0115

L_0113:
    CallWildBattleEnd

L_0115:
    VMReturn

L_0117:
    VMCall L_011F
    VMReturn

L_011F:
    EntreeForestGetInfo 1, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01A8
    WordSetLoadEntreeForestPkmName 0x8011, 0
    // "Would you like [f000]ā\u0001\u0000\nto move to the Forest Clearing?"
    SystemMessage GlobalEntreeForest_Text_WouldLikeMoveForest, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01A2
    EntreeForestToggleKeepPkm 0x8011, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_018E
    WordSetLoadEntreeForestPkmName 0x8011, 0
    // "There's no more room in the Forest\nClearing, so [f000]ā\u0001\u0000 could not move!"
    SystemMessage GlobalEntreeForest_Text_TheresNoMoreRoom_2, 2
    LastKeyWait
    SystemMessageClose
    VMReturn
    VMJump L_01A2

L_018E:
    VMCall L_0214
    // "[f000]ā\u0001\u0000 moved to\nthe Forest Clearing![f000]븁\u0000"
    SystemMessage GlobalEntreeForest_Text_MovedForestClearing, 0
    SystemMessageClose
    MapChangeEntreeForest 9
    VMReturn

L_01A2:
    VMJump L_0212

L_01A8:
    WordSetLoadEntreeForestPkmName 0x8011, 0
    // "Would you like [f000]ā\u0001\u0000\nto move to the Deepest Clearing?"
    SystemMessage GlobalEntreeForest_Text_WouldLikeMoveDeepest, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0212
    EntreeForestToggleKeepPkm 0x8011, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FE
    WordSetLoadEntreeForestPkmName 0x8011, 0
    // "There's no more room in the Deepest\nClearing, so [f000]ā\u0001\u0000 could not move!"
    SystemMessage GlobalEntreeForest_Text_TheresNoMoreRoom, 2
    LastKeyWait
    SystemMessageClose
    VMReturn
    VMJump L_0212

L_01FE:
    VMCall L_0214
    // "[f000]ā\u0001\u0000 moved to\nthe Deepest Clearing![f000]븁\u0000"
    SystemMessage GlobalEntreeForest_Text_MovedDeepestClearing, 0
    SystemMessageClose
    MapChangeEntreeForest 9
    VMReturn

L_0212:
    VMReturn

L_0214:
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    EntreeForestGetInfo 3, 0x8020
    EntreeForestGetInfo 4, 0x8021
    PVPlay 0x8020, 0x8021
    PVWait
    ActorDelete 0x8011
    VMReturn
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0

EntreeForest_Global_TriggerChangeMapA:
    ActorsPauseAll
    ActorCommandExec 255, EntreeForest_Movement_TriggerChangeMapA_Player
    ActorCommandWait
    MapChangeEntreeForest 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

EntreeForest_Movement_TriggerChangeMapA_Player:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

EntreeForest_Global_TriggerChangeMapB:
    ActorsPauseAll
    ActorCommandExec 255, EntreeForest_Movement_TriggerChangeMapB_Player
    ActorCommandWait
    MapChangeEntreeForest 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

EntreeForest_Movement_TriggerChangeMapB_Player:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

EntreeForest_Global_TriggerChangeMapC:
    ActorsPauseAll
    ActorCommandExec 255, EntreeForest_Movement_TriggerChangeMapC_Player
    ActorCommandWait
    MapChangeEntreeForest 2
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

EntreeForest_Movement_TriggerChangeMapC_Player:
    Move MOVEMENT_FACE_LEFT, 1
    MoveEnd

EntreeForest_Global_TriggerChangeMapD:
    ActorsPauseAll
    ActorCommandExec 255, EntreeForest_Movement_TriggerChangeMapD_Player
    ActorCommandWait
    MapChangeEntreeForest 3
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

EntreeForest_Movement_TriggerChangeMapD_Player:
    Move MOVEMENT_FACE_RIGHT, 1
    MoveEnd
