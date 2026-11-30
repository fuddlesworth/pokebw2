#include "asm/field_script.inc"
#include "text/script/twist_mountain_8.h"

    ScriptEntry TwistMountain8_Npc_RegigigasStatue
    ScriptEntry TwistMountain8_Bg_Engraving
    ScriptEntry TwistMountain8_Bg_Engraving_2
    ScriptEntry TwistMountain8_Bg_Engraving_3
    ScriptEntriesEnd

TwistMountain8_Npc_RegigigasStatue:
    ActorsPauseAll
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    SEPlay SEQ_SE_MESSAGE
    PokemonPartyGetCountBySpecies 378, 0x8020
    PokemonPartyGetCountBySpecies 377, 0x8021
    PokemonPartyGetCountBySpecies 379, 0x8022
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8021
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackCmp CMP_OR
    VMStackCmp CMP_OR
    VMJumpIf CMP_STACK, L_007F
    // "It's a statue of a Pokémon.\nIt exudes tremendous power..."
    SystemMessage TwistMountain8_Text_ItsStatuePokemonExudes, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_0085

L_007F:
    VMCall L_008B

L_0085:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_008B:
    // "It's a statue of a Pokémon.\nIt exudes tremendous power...[f000]븁\u0000\n..."
    SystemMessage TwistMountain8_Text_ItsStatuePokemonExudes_2, 2
    MessageWaitAdvance
    SystemMessageClose
    PVPlay 486, 0
    // "...Zut zutt!"
    ScreamMessage TwistMountain8_Text_ZutZutt, 2
    PVWait
    MessageWaitAdvance
    InfoMessageClose
    CallWildBattle 486, 68, 1
    WildBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00D5
    FlagSet EVENT_FLAG_TWIST_MOUNTAIN_8_HIDE_REGIGIGAS_STATUE
    ActorDelete 3
    CallWildBattleEnd
    VMJump L_00D7

L_00D5:
    CallWildLose

L_00D7:
    WildBattleGetResult 0x8010
    WorkCmpConst 0x8010, 0
    VMJumpIf CMP_EQ, L_00EE
    VMJump L_00F8

L_00EE:
    FlagSet EVENT_FLAG_TWIST_MOUNTAIN_8_REGIGIGAS_ENCOUNTERED
    VMJump L_0128

L_00F8:
    WorkCmpConst 0x8010, 1
    VMJumpIf CMP_EQ, L_0118
    WorkCmpConst 0x8010, 2
    VMJumpIf CMP_EQ, L_0118
    VMJump L_0128

L_0118:
    // "Regigigas disappeared\nsomewhere into the passage..."
    SystemMessage TwistMountain8_Text_RegigigasDisappearedSomewhereInto, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_0128

L_0128:
    VMReturn

TwistMountain8_Bg_Engraving:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    // "[f000]Ā\u0001\u0000 read the\nengraved writing...[f000]븁\u0000\n“A body of rock.\nTo summon the king,[f000]븀\u0000\nsuch a thing must be obtained...\""
    InfoMessage TwistMountain8_Text_ReadEngravedWritingBody, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TwistMountain8_Bg_Engraving_2:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    // "[f000]Ā\u0001\u0000 read the\nengraved writing...[f000]븁\u0000\n“A body of ice.\nTo summon the king,[f000]븀\u0000\nsuch a thing must be obtained...\""
    InfoMessage TwistMountain8_Text_ReadEngravedWritingBody_2, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

TwistMountain8_Bg_Engraving_3:
    ActorsPauseAll
    WordSetPlayerName 0
    SEPlay SEQ_SE_MESSAGE
    // "[f000]Ā\u0001\u0000 read the\nengraved writing...[f000]븁\u0000\n“A body of steel.\nTo summon the king,[f000]븀\u0000\nsuch a thing must be obtained...\""
    InfoMessage TwistMountain8_Text_ReadEngravedWritingBody_3, 2
    LastKeyWait
    InfoMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
