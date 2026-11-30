#include "asm/field_script.inc"
#include "text/script/global_field_notice.h"

    ScriptEntry FieldNotice_Global_RepelWornOff
    ScriptEntry FieldNotice_Global_NothingHere
    ScriptEntry FieldNotice_Global_SweetScentFaded
    ScriptEntry FieldNotice_Global_PhenomenonItem
    ScriptEntry FieldNotice_Global_FishLanded
    ScriptEntry FieldNotice_Global_FishNoBite
    ScriptEntry FieldNotice_Global_ReeledTooEarly
    ScriptEntry FieldNotice_Global_ReeledTooLate
    ScriptEntry FieldNotice_Global_WarpedEntralink
    ScriptEntry FieldNotice_Global_EntralinkMissionOngoing
    ScriptEntry FieldNotice_Global_CantWarpEntralinkHere
    ScriptEntry FieldNotice_Global_CantWarpThere
    ScriptEntry FieldNotice_Global_CantWarpEntralinkBecause
    ScriptEntry FieldNotice_Global_ConnectionLost
    ScriptEntry FieldNotice_Global_RepelAnother
    ScriptEntry FieldNotice_Global_CantWarpEntralinkIf
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

FieldNotice_Global_RepelWornOff:
    ActorsPauseAll
    // "Repel's effect wore off!"
    SystemMessage GlobalFieldNotice_Text_RepelsEffectWoreOff, 2
    LastKeyWait
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_RepelAnother:
    ActorsPauseAll
    WorkSetConst 0x8021, 0
    // "Repel's effect wore off!\nUse another?"
    SystemMessage GlobalFieldNotice_Text_RepelsEffectWoreOff_2, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0093
    RepelRearm 0x8021
    WordSetPlayerName 0
    WordSetItemName 1, 0x8021
    // "[f000]Ā\u0001\u0000 used the\n[f000]ĉ\u0001\u0001!"
    SystemMessage GlobalFieldNotice_Text_Used, 2
    LastKeyWait

L_0093:
    SystemMessageClose
    WorkSetConst 0x8021, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_NothingHere:
    ActorsPauseAll
    // "There appears to be nothing here..."
    SystemMessage GlobalFieldNotice_Text_ThereAppearsNothingHere, 2
    LastKeyWait
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_SweetScentFaded:
    ActorsPauseAll
    // "The sweet scent faded for\nsome reason..."
    SystemMessage GlobalFieldNotice_Text_SweetScentFadedSome, 2
    LastKeyWait
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_PhenomenonItem:
    ActorsPauseAll
    WorkSetConst 0x8022, 0
    PhenomenonGetItemID 0x8022
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 0x8022
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_End_4)
    VMStackPop 0x8001
    VMStackPop 0x8000
    WorkSetConst 0x8022, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_FishLanded:
    ActorsPauseAll
    // "Landed a Pokémon![f000]븁\u0000"
    SystemMessage GlobalFieldNotice_Text_LandedPokemon, 2
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_FishNoBite:
    ActorsPauseAll
    // "Not even a nibble...[f000]븁\u0000"
    SystemMessage GlobalFieldNotice_Text_NotEvenNibble, 2
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_ReeledTooEarly:
    ActorsPauseAll
    // "Reeled it in too quickly![f000]븁\u0000"
    SystemMessage GlobalFieldNotice_Text_ReeledTooQuickly, 2
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_ReeledTooLate:
    ActorsPauseAll
    // "Reeled it in too late![f000]븁\u0000"
    SystemMessage GlobalFieldNotice_Text_ReeledTooLate, 2
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_WarpedEntralink:
    ActorsPauseAll
    WordSetPlayerName 0
    // "[f000]Ā\u0001\u0000 warped to the Entralink![f000]븁\u0000"
    SystemMessage GlobalFieldNotice_Text_WarpedEntralink, 2
    SystemMessageClose
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0165
    PlayerSetSpecialSequence 1

L_0165:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_EntralinkMissionOngoing:
    ActorsPauseAll
    WordSetPlayerName 0
    // "Participating in an ongoing mission\nat the Entralink![f000]븁\u0000\nYou'll return here after the mission.[f000]븁\u0000\nYou will warp to another person's\nEntralink to participate in the mission![f000]븁\u0000"
    SystemMessage GlobalFieldNotice_Text_ParticipatingOngoingMissionEntralink, 2
    SystemMessageClose
    PlayerGetExState 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0193
    PlayerSetSpecialSequence 1

L_0193:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_CantWarpEntralinkHere:
    ActorsPauseAll
    // "You can't warp to the Entralink here!"
    SystemMessage GlobalFieldNotice_Text_CantWarpEntralinkHere, 2
    LastKeyWait
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_CantWarpThere:
    ActorsPauseAll
    // "You can't warp because there is a\nmission going on at the Entralink."
    SystemMessage GlobalFieldNotice_Text_CantWarpBecauseThere, 2
    LastKeyWait
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_CantWarpEntralinkBecause:
    ActorsPauseAll
    // "You can't warp to the Entralink because\nyou are connecting with someone."
    SystemMessage GlobalFieldNotice_Text_CantWarpEntralinkBecause, 2
    LastKeyWait
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_ConnectionLost:
    ActorsPauseAll
    // "The connection has been lost."
    SystemMessage GlobalFieldNotice_Text_ConnectionHasBeenLost, 2
    LastKeyWait
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldNotice_Global_CantWarpEntralinkIf:
    ActorsPauseAll
    // "You can't warp to the Entralink\nif you have someone with you."
    SystemMessage GlobalFieldNotice_Text_CantWarpEntralinkIf, 2
    LastKeyWait
    SystemMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
