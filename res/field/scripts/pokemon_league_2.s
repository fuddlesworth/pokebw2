#include "asm/field_script.inc"
#include "text/script/pokemon_league_2.h"

    ScriptEntry PokemonLeague2_Init_SetVisible
    ScriptEntry PokemonLeague2_Event_LiftAnimation
    ScriptEntry PokemonLeague2_Bg_Statue
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

PokemonLeague2_Init_SetVisible:
    FlagGet EVENT_FLAG_0x016f, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_003B
    BMSetVisible 8, 31, 50, 0
    RTReserveScript 2

L_003B:
    VMHalt

PokemonLeague2_Event_LiftAnimation:
    ActorsPauseAll
    FlagReset EVENT_FLAG_0x016f
    BMSetVisible 8, 31, 50, 1
    BMCreateHandleByGPosition 0x8020, 8, 31, 50
    BMHndAudioVisualAnimPlay 0x8020, 0
    BMHndAnimWait 0x8020
    BMReleaseHandle 0x8020
    SEPlay SEQ_SE_FLD_118
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PokemonLeague2_Bg_Statue:
    ActorsPauseAll
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    FlagGet EVENT_FLAG_POKEMON_LEAGUE_BEAT_SHAUNTAL, 0x8021
    FlagGet EVENT_FLAG_POKEMON_LEAGUE_BEAT_GRIMSLEY, 0x8022
    FlagGet EVENT_FLAG_POKEMON_LEAGUE_BEAT_MARSHAL, 0x8023
    FlagGet EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN, 0x8024
    VMStackPush 0x8021
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8022
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackPush 0x8024
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_00EC
    CallLeagueLiftWarp
    VMJump L_00F9

L_00EC:
    SEPlay SEQ_SE_MESSAGE
    // "Words are engraved on the statue:[f000]븁\u0000\n“Four great warriors form\n this Pokémon League.[f000]븁\u0000\n To the southwest is one who\n does not fear the Ghost type.[f000]븁\u0000\n To the southeast is one who\n channels the power of the Fighting type.[f000]븁\u0000\n To the northwest is one who\n has mastered the Dark type.[f000]븁\u0000\n To the northeast is one who\n knows the mind of the Psychic type.[f000]븁\u0000\n If you can defeat these warriors with\n your courage and wisdom,[f000]븀\u0000\n you shall be led to the summit,[f000]븀\u0000\n where the strongest Champion awaits.\""
    InfoMessage PokemonLeague2_Text_WordsEngravedStatueFour, 2
    LastKeyWait
    MessageWindowCloseAll

L_00F9:
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8021, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
