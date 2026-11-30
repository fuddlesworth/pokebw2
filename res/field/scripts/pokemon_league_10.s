#include "asm/field_script.inc"
#include "text/script/pokemon_league_10.h"

    ScriptEntry PokemonLeague10_Event_HallOfFame
    ScriptEntriesEnd

PokemonLeague10_Event_HallOfFame:
    ActorsPauseAll
    ActorCommandExec 255, PokemonLeague10_Movement_HallOfFame_Player_1
    ActorCommandWait
    VMSleep 8
    SEPlay SEQ_SE_KAIDAN
    ActorNew 8, 19, 0, 251, 298, 0
    SEWait
    ActorCommandExec 251, PokemonLeague10_Movement_HallOfFame_Npc251_1
    ActorCommandWait
    WordSetPlayerName 0
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_005E
    // "Iris: So, this room is\nthe Hall of Fame![f000]븁\u0000\nYour name and your Pokémon's\nnames will be recorded here[f000]븀\u0000\nso these important things will never[f000]븀\u0000\nbe forgotten:[f000]븁\u0000\nThat you are an excellent and\nkind Trainer![f000]븁\u0000\nThat you are considerate toward\nyour Pokémon, and you give them[f000]븀\u0000\nyour whole heart![f000]븁\u0000\nAnd that your wonderful Pokémon\nbelieve in their Trainer with all[f000]븀\u0000\ntheir hearts, and together you have[f000]븀\u0000\na strength that knows no bounds![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague10_Text_IrisRoomHallFame, 251, 0, 0
    MessageWindowCloseAll
    VMJump L_006C

L_005E:
    // "Iris: You've made it here again![f000]븁\u0000\nYour name and your Pokémon's\nnames will be recorded here[f000]븀\u0000\nso these important things will never[f000]븀\u0000\nbe forgotten:[f000]븁\u0000\nThat you are an excellent and\nkind Trainer![f000]븁\u0000\nThat you are considerate toward\nyour Pokémon, and you give them[f000]븀\u0000\nyour whole heart![f000]븁\u0000\nAnd that your wonderful Pokémon\nbelieve in their Trainer with all[f000]븀\u0000\ntheir hearts, and together you have[f000]븀\u0000\na strength that knows no bounds![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague10_Text_IrisYouveMadeHere, 251, 0, 0
    MessageWindowCloseAll

L_006C:
    ActorCommandExec 251, PokemonLeague10_Movement_HallOfFame_Npc251_2
    ActorCommandExec 255, PokemonLeague10_Movement_HallOfFame_Player_2
    ActorCommandWait
    EvCameraInit
    EvCameraUnbind
    EvCameraMoveTo 9688, 0, 0xed000, 0x88000, 0x2001f, 0x48000, 20
    EvCameraWait
    WorkSetConst 0x8020, 0
    TrainerCardGetSex 0x8020
    ActorCommandExec 251, PokemonLeague10_Movement_HallOfFame_Npc251_3
    VMSleep 8
    ActorCommandExec 255, PokemonLeague10_Movement_HallOfFame_Player_3
    ActorCommandWait
    VMStackPush 0x8020
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_00E3
    // "Hey, c'mon![f000]븁\u0000\nOh, excuse me...\n[f000]ă\u0001\u0000![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague10_Text_HeyCmonOhExcuse, 251, 0, 0
    ActorMessageClose
    VMJump L_00F1

L_00E3:
    // "Hey, c'mon![f000]븁\u0000\nOh, excuse me...\n[f000]ă\u0001\u0000![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague10_Text_HeyCmonOhExcuse_2, 251, 0, 0
    ActorMessageClose

L_00F1:
    ActorCommandExec 255, PokemonLeague10_Movement_HallOfFame_Player_4
    VMSleep 8
    ActorCommandExec 251, PokemonLeague10_Movement_HallOfFame_Player_4
    ActorCommandWait
    // "To the Trainer standing before me!\nAnd to the Pokémon at your side![f000]븁\u0000\nYour beautiful bond has\ngrown strong through battle![f000]븁\u0000\nIn order to make this\nbond an eternal treasure,[f000]븀\u0000\nyour names shall be recorded here![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, PokemonLeague10_Text_TrainerStandingBeforePokemon, 251, 0, 0
    ActorMessageClose
    BMPlayHOFMachineSequence
    EvCameraEnd
    MedalIsObtained EVENT_WORK_LOCAL_0E, 253
    PokemonPartyGetCount EVENT_WORK_LOCAL_0F, 0
    PokemonPartyGetCount EVENT_WORK_LOCAL_0D, 3
    WorkSub EVENT_WORK_LOCAL_0F, EVENT_WORK_LOCAL_0D
    VMStackPush EVENT_WORK_LOCAL_0E
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMStackPush EVENT_WORK_LOCAL_0F
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMStackCmp CMP_AND
    VMJumpIf CMP_STACK, L_0158
    MedalGive 253

L_0158:
    MedalDiscover 236
    MedalDiscover 237
    MedalDiscover 238
    MedalDiscover 239
    MedalDiscover 240
    MedalDiscover 241
    MedalDiscover 242
    MedalDiscover 243
    MedalDiscover 244
    MedalDiscover 245
    MedalDiscover 246
    MedalDiscover 247
    MedalDiscover 248
    MedalDiscover 249
    MedalDiscover 250
    MedalDiscover 251
    MedalDiscover 252
    MedalDiscover 253
    MedalDiscover 102
    MedalDiscover 136
    MedalDiscover 124
    VMStackPushFlag EVENT_FLAG_GAME_CLEARED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_01CD
    FadeOutBlackQ
    FadeWait
    CallGameClear 0
    .byte 0x1e
    .byte 0x00
    VMStackPushConst 0

L_01CD:
    FadeOutBlackQ
    FadeWait
    CallGameClear 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

PokemonLeague10_Movement_HallOfFame_Npc251_1:
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_WALK_UP_8F, 3
    Move MOVEMENT_WALK_LEFT_8F, 1
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PokemonLeague10_Movement_HallOfFame_Player_2:
    Move MOVEMENT_WALK_UP_8F, 13
    MoveEnd

PokemonLeague10_Movement_HallOfFame_Npc251_2:
    Move MOVEMENT_WALK_UP_8F, 11
    Move MOVEMENT_WALK_RIGHT_8F, 1
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd

PokemonLeague10_Movement_HallOfFame_Player_1:
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    VMStackDiv
    VMNop2
    PokemonPartyGetSpecies 0, 14
    VMNop2
    PokemonPartyGetSpecies 0, 0
    VMNop2
    PokemonPartyGetSpecies 0, 1
    VMNop2
    PokemonPartyGetSpecies 0, 2
    VMNop2
    PokemonPartyGetSpecies 0, 3
    VMNop2
    PokemonPartyGetSpecies 0, 15
    VMHalt
    PokemonPartyGetSpecies 0, 14
    VMHalt
    .byte 0xfe
    .balign 4, 0
    Move MOVEMENT_WALK_LEFT_16F, 1
    MoveEnd

PokemonLeague10_Movement_HallOfFame_Player_4:
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd

PokemonLeague10_Movement_HallOfFame_Npc251_3:
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd

PokemonLeague10_Movement_HallOfFame_Player_3:
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
