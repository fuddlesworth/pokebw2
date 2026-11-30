#include "asm/field_script.inc"
#include "text/script/global_common.h"

    ScriptEntry System_Global_Passerby
    ScriptEntry System_Global_HealParty
    ScriptEntry System_Global_SaveCheck
    ScriptEntry System_Global_SaveGame
    ScriptEntry System_Global_EndCommunication
    ScriptEntry System_Global_WirelessOff
    ScriptEntry System_Global_SetItemName
    ScriptEntriesEnd

System_Global_Passerby:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

System_Global_HealParty:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    FadeInBlackQ_01A8
    FadeWait
    PlayerSetSpecialSequence 64
    ActorCommandExec 255, System_Movement_HealParty_Player_1
    ActorCommandWait
    PlayerSetSpecialSequence 8
    ActorCommandExec 255, System_Movement_HealParty_Player_2
    ActorCommandWait
    PlayerGetGPosition 0x8020, 0x8021
    WorkSub 0x8021, 2
    ActorFindByGPosition 0x8011, 0x8022, 0x8020, 0, 0x8021
    PokemonPartyRecoverAll
    VMStackPush 0x8022
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_009B
    // "First, let's restore your Pokémon\nto full health."
    ActorMessage MSGFILE_SCRIPT, GlobalCommon_Text_FirstLetsRestorePokemon, 0x8011, 0, 0
    VMCall L_0144
    ActorMessageClose

L_009B:
    PlayerSetSpecialSequence 64
    ActorCommandExec 255, System_Movement_HealParty_Player_3
    ActorCommandWait
    PlayerSetSpecialSequence 8
    VMStackPush 0x8022
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0105
    ActorCommandExec 0x8011, System_Movement_HealParty_Actor_1
    ActorCommandWait
    TrainerCardHasBadge 0x8010, 0
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00F5
    // "Please visit a Pokémon Center when your\nPokémon's HP goes down.[f000]븁\u0000\nIf you're planning to travel any\ndistance, you should stock up on Potions[f000]븀\u0000\nat a Poké Mart.[f000]븁\u0000\nGood luck, Trainer!"
    ActorMessage MSGFILE_SCRIPT, GlobalCommon_Text_PleaseVisitPokemonCenter, 0x8011, 0, 0
    VMJump L_0101

L_00F5:
    // "There! All happy and healthy![f000]븁\u0000\nGood luck and take care!"
    ActorMessage MSGFILE_SCRIPT, GlobalCommon_Text_ThereAllHappyHealthy, 0x8011, 0, 0

L_0101:
    LastKeyWait
    ActorMessageClose

L_0105:
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8020, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

System_Movement_HealParty_Player_1:
    Move MOVEMENT_STAY_WALK_16F_41F, 1
    MoveEnd

System_Movement_HealParty_Player_2:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

System_Movement_HealParty_Player_3:
    Move MOVEMENT_STEP_DOWN_FACE_RIGHT_8F, 1
    MoveEnd

System_Movement_HealParty_Actor_1:
    Move MOVEMENT_STAY_WALK_32F_40F, 1
    Move MOVEMENT_WAIT_15F, 1
    MoveEnd

L_0144:
    WorkSetConst 0x8023, 0
    ActorCommandExec 0x8011, System_Movement_HealParty_Actor_2
    ActorCommandWait
    PokemonPartyGetCount 0x8023, 1
    PokecenPlayHealingSequence 0x8023
    ActorCommandExec 0x8011, System_Movement_HealParty_Actor_3
    ActorCommandWait
    VMReturn
    .byte 0x28
    .byte 0x00
    .byte 0x23
    .byte 0x80
    .balign 4, 0

System_Movement_HealParty_Actor_2:
    Move MOVEMENT_FACE_UP, 1
    MoveEnd

System_Movement_HealParty_Actor_3:
    Move MOVEMENT_FACE_DOWN, 1
    MoveEnd

System_Global_SaveCheck:
    WorkSetConst 0x8024, 0
    SaveDataCheckRequired 0x8024
    WorkCmpConst 0x8024, 1
    VMJumpIf CMP_EQ, L_019D
    VMJump L_01A9

L_019D:
    VMCall System_Global_SaveGame
    VMJump L_01C8

L_01A9:
    WorkCmpConst 0x8024, 0
    VMJumpIf CMP_EQ, L_01BC
    VMJump L_01C8

L_01BC:
    WorkSetConst 0x8000, 0
    VMJump L_01C8

L_01C8:
    RTEndGlobal
    WorkSetConst 0x8024, 0
    VMHalt

System_Global_SaveGame:
    VMCall L_01DC
    RTEndGlobal
    VMHalt

L_01DC:
    WorkSetConst 0x8025, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8029, 0
    WorkSetConst 0x8001, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8004, 0
    WorkSetConst 0x8029, 0
    SaveDataGetStatus 0x8026, 0x8027, 0x8028
    FieldSubscreenChange 0
    // "Would you like to save the game?"
    SystemMessage GlobalCommon_Text_WouldLikeSaveGame, 2
    YesNoWindow 0x8029
    VMStackPush 0x8029
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0247
    WorkSetConst 0x8025, 1

L_0247:
    SystemMessageClose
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
    VMJumpIf CMP_STACK, L_028A
    // "There is already a saved game file.\nIt is impossible to save.[f000]븁\u0000\nPlease refer to the Instruction\nBooklet for details.[f000]븁\u0000\nPress Up + SELECT + B Button on\nthe title screen if you want to erase[f000]븀\u0000\nthe current saved game file.[f000]븁\u0000"
    SystemMessage GlobalCommon_Text_ThereAlreadySavedGame_2, 2
    SystemMessageClose
    WorkSetConst 0x8025, 0

L_028A:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0329
    WorkCmpConst 0x8028, 0
    VMJumpIf CMP_EQ, L_02B0
    VMJump L_02BC

L_02B0:
    // "Saving...\nDon't turn off the power."
    SystemMessageAsync GlobalCommon_Text_SavingDontTurnOff, 2
    VMJump L_02DB

L_02BC:
    WorkCmpConst 0x8028, 1
    VMJumpIf CMP_EQ, L_02CF
    VMJump L_02DB

L_02CF:
    // "Saving a lot of data...\nDon't turn off the power."
    SystemMessageAsync GlobalCommon_Text_SavingLotDataDont, 2
    VMJump L_02DB

L_02DB:
    VMSleep 1
    MessageSetLoadingSpinner 0
    SaveDataWrite 0x8029
    SEStop
    SystemMessageClose
    VMStackPush 0x8029
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_031B
    SEPlay SEQ_SE_SAVE
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 saved the game."
    SystemMessage GlobalCommon_Text_SavedGame, 2
    MessageWaitAdvance
    SystemMessageClose
    WorkSetConst 0x8000, 0
    VMJump L_0329

L_031B:
    // "Save error.[f000]븁\u0000"
    SystemMessage GlobalCommon_Text_SaveError, 2
    SystemMessageClose
    WorkSetConst 0x8000, 1

L_0329:
    VMStackPush 0x8025
    VMStackPushConst 1
    VMStackCmp CMP_NE
    VMJumpIf CMP_STACK, L_0342
    WorkSetConst 0x8000, 1

L_0342:
    FieldSubscreenReturn
    VMReturn
    WorkSetConst 0x8029, 0
    WorkSetConst 0x8028, 0
    WorkSetConst 0x8027, 0
    WorkSetConst 0x8026, 0
    WorkSetConst 0x8025, 0

System_Global_EndCommunication:
    VMCall L_036E
    RTEndGlobal
    VMHalt

L_036E:
    GameCommGetStatus 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_038D
    WorkSetConst 0x8000, 0
    VMReturn

L_038D:
    VMStackPush 0x8010
    VMStackPushConst 2
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03D9
    // "It looks like you are connecting\nwith somebody. Is it OK to disconnect?"
    SystemMessage GlobalCommon_Text_LooksLikeConnectingSomebody, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03C7
    WorkSetConst 0x8000, 1
    SystemMessageClose
    VMReturn

L_03C7:
    // "Ending communication.\nPlease wait."
    SystemMessage GlobalCommon_Text_EndingCommunicationPleaseWait, 2
    GameCommDisconnect 0x8000
    SystemMessageClose
    VMJump L_03DD

L_03D9:
    GameCommDisconnect 0x8000

L_03DD:
    VMReturn

System_Global_WirelessOff:
    // "Wireless communications are turned OFF.\nTurn wireless communications ON[f000]븀\u0000\nin the System Settings.[f000]븀\u0000\nError code: 50699[f000]븁\u0000"
    SystemMessage GlobalCommon_Text_WirelessCommunicationsTurnedOff, 2
    SystemMessageClose
    RTEndGlobal

System_Global_SetItemName:
    ActorsPauseAll
    WorkSetConst 0x802a, 0
    WorkSetConst 0x802a, 24
    WorkAdd 0x802a, 0x8000
    WordSetPlayerName 0
    WordSetItemName 1, 0x8001
    SystemMessage 0x802a, 2
    LastKeyWait
    SystemMessageClose
    WorkSetConst 0x802a, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
