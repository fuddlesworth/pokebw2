#include "asm/field_script.inc"
#include "text/script/relic_castle_23.h"

    ScriptEntry RelicCastle23_Npc_VolcaronaBattle
    ScriptEntriesEnd

RelicCastle23_Npc_VolcaronaBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    PVPlay 637, 0
    // "Vraahhbrbrbr!"
    ScreamMessage RelicCastle23_Text_Vraahhbrbrbr, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    VMStackPushFlag EVENT_FLAG_RELIC_CASTLE_23_VOLCARONA_BATTLE_DONE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_003E
    CallWildBattle 637, 35, 1
    VMJump L_0046

L_003E:
    CallWildBattle 637, 65, 1

L_0046:
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0071
    FlagSet EVENT_FLAG_RELIC_CASTLE_23_HIDE_VOLCARONA
    FlagSet EVENT_FLAG_RELIC_CASTLE_23_VOLCARONA_BATTLE_DONE
    ActorDelete 0
    CallWildBattleEnd
    VMJump L_0073

L_0071:
    CallWildLose

L_0073:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_008A
    VMJump L_0094

L_008A:
    FlagSet EVENT_FLAG_RELIC_CASTLE_23_VOLCARONA_ENCOUNTERED
    VMJump L_00C4

L_0094:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_00B4
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_00B4
    VMJump L_00C4

L_00B4:
    // "Volcarona quietly flew away..."
    SystemMessage RelicCastle23_Text_VolcaronaQuietlyFlewAway, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_00C4

L_00C4:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
