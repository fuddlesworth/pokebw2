#include "asm/field_script.inc"
#include "text/script/global_field_move.h"

    ScriptEntry FieldMove_Global_StrengthBoulder
    ScriptEntry FieldMove_Global_UseStrength
    ScriptEntry FieldMove_Global_SurfPrompt
    ScriptEntry FieldMove_Global_UseSurf
    ScriptEntry FieldMove_Global_CutTreePrompt
    ScriptEntry FieldMove_Global_UseCut
    ScriptEntry FieldMove_Global_WaterfallPrompt
    ScriptEntry FieldMove_Global_UseWaterfall
    ScriptEntry FieldMove_Global_UseFlash
    ScriptEntry FieldMove_Global_UseTeleport
    ScriptEntry FieldMove_Global_UseDig
    ScriptEntry FieldMove_Global_DivePrompt
    ScriptEntry FieldMove_Global_SetPokemonName
    ScriptEntry FieldMove_Global_UseFlashB
    ScriptEntry FieldMove_Global_UseStrengthB
    ScriptEntry FieldMove_Global_WaterfallClimb
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0

L_0048:
    // "[f000]ć\u0001\u0000 can't be used if you have\nsomeone with you."
    SystemMessage GlobalFieldMove_Text_CantUsedIfHave, 2
    LastKeyWait
    SystemMessageClose
    VMReturn

FieldMove_Movement_Unused:
    Move MOVEMENT_DASH_DOWN_6F, 1
    MoveEnd

L_005C:
    PlayerSetSpecialSequence 128
    ActorCommandExec 255, FieldMove_Movement_Unused
    ActorCommandWait
    VMReturn

L_006C:
    PlayerSetSpecialSequence 8
    VMReturn

FieldMove_Global_StrengthBoulder:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    FlagGet EVENT_FLAG_STRENGTH_ACTIVE, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_009D
    VMCall L_00ED
    VMJump L_00E7

L_009D:
    PokemonPartyHasMoveAny 0x8010, 70
    VMStackPush 0x8010
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00C2
    VMCall L_00F9
    VMJump L_00E7

L_00C2:
    // "It's a big boulder, but a Pokémon\nmay be able to push it aside.[f000]븁\u0000\nWould you like to use Strength?"
    SystemMessage GlobalFieldMove_Text_ItsBigBoulderBut, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E7
    VMCall L_0105

L_00E7:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_00ED:
    // "Strength made it possible to move\nboulders around."
    SystemMessage GlobalFieldMove_Text_StrengthMadePossibleMove, 2
    LastKeyWait
    SystemMessageClose
    VMReturn

L_00F9:
    // "It's a big boulder, but a Pokémon\nmay be able to push it aside."
    SystemMessage GlobalFieldMove_Text_ItsBigBoulderBut_2, 2
    LastKeyWait
    SystemMessageClose
    VMReturn

L_0105:
    WorkSetConst 0x8021, 0
    FlagSet EVENT_FLAG_STRENGTH_ACTIVE
    BroadcastGameBeacon 1, 70, 0
    PokemonPartyHasMoveAny 0x8021, 70
    WordSetPartyPokemonName 0, 0x8021
    // "[f000]Ă\u0001\u0000 used Strength![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedStrength, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8021
    VMCall L_006C
    // "[f000]Ă\u0001\u0000's Strength made it\npossible to move boulders around!"
    SystemMessage GlobalFieldMove_Text_SStrengthMadePossible, 2
    LastKeyWait
    SystemMessageClose
    WorkSetConst 0x8021, 0
    VMReturn

FieldMove_Global_UseStrength:
    ActorsPauseAll
    FlagGet EVENT_FLAG_STRENGTH_ACTIVE, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0173
    VMCall L_00ED
    VMJump L_01A6

L_0173:
    FlagSet EVENT_FLAG_STRENGTH_ACTIVE
    BroadcastGameBeacon 1, 70, 0
    WordSetPartyPokemonName 0, 0x8000
    // "[f000]Ă\u0001\u0000 used Strength![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedStrength, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8000
    VMCall L_006C
    // "[f000]Ă\u0001\u0000's Strength made it\npossible to move boulders around!"
    SystemMessage GlobalFieldMove_Text_SStrengthMadePossible, 2
    LastKeyWait
    SystemMessageClose

L_01A6:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldMove_Global_SurfPrompt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    PokemonPartyHasMoveAny 0x8010, 57
    VMStackPush 0x8010
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01D7
    VMCall L_0226
    VMJump L_0220

L_01D7:
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01FB
    WordSetMoveName 0, MOVE_SURF
    VMCall L_0048
    VMJump L_0220

L_01FB:
    // "The water is a deep blue...\nWould you like to surf on it?"
    SystemMessage GlobalFieldMove_Text_WaterDeepBlueWould, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0220
    VMCall L_0232

L_0220:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0226:
    // "Surf can't be used if you have\nsomeone with you."
    SystemMessage GlobalFieldMove_Text_SurfCantUsedIf, 2
    LastKeyWait
    SystemMessageClose
    VMReturn

L_0232:
    PokemonPartyHasMoveAny 0x8010, 57
    WorkGet 0x8008, 0x8010
    WordSetPartyPokemonName 0, 0x8010
    // "[f000]Ă\u0001\u0000 used Surf![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedSurf, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8008
    PlayerSetSpecialSequence 1
    CallSurf
    BroadcastGameBeacon 1, 57, 0
    VMReturn

FieldMove_Global_UseSurf:
    ActorsPauseAll
    WordSetPartyPokemonName 0, 0x8000
    // "[f000]Ă\u0001\u0000 used Surf![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedSurf, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8000
    VMCall L_006C
    CallSurf
    BroadcastGameBeacon 1, 57, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldMove_Global_CutTreePrompt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    PokemonPartyHasMoveAny 0x8010, 15
    VMStackPush 0x8010
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02BF
    VMCall L_02F0
    VMJump L_02EA

L_02BF:
    // "This tree looks like it can be\ncut down! Would you like to cut it?"
    SystemMessage GlobalFieldMove_Text_TreeLooksLikeCan, 2
    YesNoWindow 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_02E8
    VMCall L_02FC
    VMJump L_02EA

L_02E8:
    SystemMessageClose

L_02EA:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_02F0:
    // "This tree looks like it can be\ncut down!"
    SystemMessage GlobalFieldMove_Text_TreeLooksLikeCan_2, 2
    LastKeyWait
    SystemMessageClose
    VMReturn

L_02FC:
    PokemonPartyHasMoveAny 0x8010, 15
    WorkGet 0x8008, 0x8010
    WordSetPartyPokemonName 0, 0x8010
    // "[f000]Ă\u0001\u0000 used Cut![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedCut, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8008
    VMCall L_006C
    CallCut
    BroadcastGameBeacon 1, 15, 0
    VMSleep 3
    ActorDelete 0x8011
    SEPlay SEQ_SE_FLD_02
    VMSleep 1
    VMReturn

FieldMove_Global_UseCut:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    WordSetPartyPokemonName 0, 0x8000
    // "[f000]Ă\u0001\u0000 used Cut![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedCut, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8000
    VMCall L_006C
    CallCut
    BroadcastGameBeacon 1, 15, 0
    VMSleep 3
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    PlayerGetActorInFront 0x8022, 0x8023
    VMStackPush 0x8023
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_039B
    ActorDelete 0x8022

L_039B:
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8022, 0
    SEPlay SEQ_SE_FLD_02
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldMove_Global_WaterfallPrompt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    PokemonPartyHasMoveAny 0x8010, 127
    VMStackPush 0x8010
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_03DC
    VMCall L_042B
    VMJump L_0425

L_03DC:
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0400
    WordSetMoveName 0, MOVE_WATERFALL
    VMCall L_0048
    VMJump L_0425

L_0400:
    // "It's a large waterfall.\nWould you like to use Waterfall?"
    SystemMessage GlobalFieldMove_Text_ItsLargeWaterfallWould, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0425
    VMCall L_0437

L_0425:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_042B:
    // "A wall of water is crashing down with\na mighty roar."
    SystemMessage GlobalFieldMove_Text_WallWaterCrashingDown, 2
    LastKeyWait
    SystemMessageClose
    VMReturn

L_0437:
    WorkSetConst 0x8024, 0
    PokemonPartyHasMoveAny 0x8024, 127
    WordSetPartyPokemonName 0, 0x8024
    // "[f000]Ă\u0001\u0000 used Waterfall![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedWaterfall, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8024
    VMCall L_006C
    CallWaterfall 0x8024
    BroadcastGameBeacon 1, 127, 0
    WorkSetConst 0x8024, 0
    VMReturn

FieldMove_Global_UseWaterfall:
    ActorsPauseAll
    WordSetPartyPokemonName 0, 0x8000
    // "[f000]Ă\u0001\u0000 used Waterfall![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedWaterfall, 2
    SystemMessageClose
    PlayHMCutInEffect 0x8000
    CallWaterfall 0x8000
    BroadcastGameBeacon 1, 127, 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldMove_Global_WaterfallClimb:
    ActorsPauseAll
    CallWaterfall 0
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldMove_Global_UseFlash:
    ActorsPauseAll
    WordSetPartyPokemonName 0, 0x8000
    // "[f000]Ă\u0001\u0000 used Flash![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedFlash, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8000
    VMCall L_006C
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldMove_Global_UseTeleport:
    ActorsPauseAll
    WordSetPartyPokemonName 0, 0x8000
    // "[f000]Ă\u0001\u0000 used Teleport![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedTeleport, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8000
    VMCall L_006C
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldMove_Global_UseDig:
    ActorsPauseAll
    WordSetPartyPokemonName 0, 0x8000
    // "[f000]Ă\u0001\u0000 used Dig![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedDig, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8000
    VMCall L_006C
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldMove_Global_DivePrompt:
    ActorsPauseAll
    PokemonPartyHasMoveAny 0x8010, 291
    VMStackPush 0x8010
    VMStackPushConst 6
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_053F
    // "It's a deep part of the sea, but a\nPokémon may be able to dive down."
    SystemMessage GlobalFieldMove_Text_ItsDeepPartSea, 2
    LastKeyWait
    SystemMessageClose
    VMJump L_0599

L_053F:
    VMStackPushFlag EVENT_FLAG_0x0966
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0563
    WordSetMoveName 0, MOVE_DIVE
    VMCall L_0048
    VMJump L_0599

L_0563:
    // "It's a deep part of the sea.\nWould you like to use Dive?"
    SystemMessage GlobalFieldMove_Text_ItsDeepPartSea_2, 2
    YesNoWindow 0x8010
    SystemMessageClose
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0599
    PokemonPartyHasMoveAny 0x8010, 291
    WorkGet 0x8008, 0x8010
    WordSetPartyPokemonName 0, 0x8010
    VMCall L_059F

L_0599:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_059F:
    // "[f000]Ă\u0001\u0000 used Dive![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedDive, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8008
    VMCall L_006C
    CallDiving 0
    BroadcastGameBeacon 1, 291, 0
    VMReturn

FieldMove_Global_SetPokemonName:
    ActorsPauseAll
    WordSetPartyPokemonName 0, 0x8000
    WorkGet 0x8008, 0x8000
    VMCall L_059F
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldMove_Global_UseFlashB:
    ActorsPauseAll
    FlagGet EVENT_FLAG_ABYSSAL_RUINS_WALL_A_MOVED, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0616
    WordSetPartyPokemonName 0, 0x8000
    // "[f000]Ă\u0001\u0000 used Flash![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedFlash, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8000
    VMCall L_006C

L_0616:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

FieldMove_Global_UseStrengthB:
    ActorsPauseAll
    FlagGet EVENT_FLAG_ABYSSAL_RUINS_WALL_B_MOVED, 0x8010
    VMStackPush 0x8010
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0654
    WordSetPartyPokemonName 0, 0x8000
    // "[f000]Ă\u0001\u0000 used Strength![f000]븁\u0000"
    SystemMessage GlobalFieldMove_Text_UsedStrength, 2
    SystemMessageClose
    VMCall L_005C
    PlayHMCutInEffect 0x8000
    VMCall L_006C

L_0654:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
