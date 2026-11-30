#include "asm/field_script.inc"
#include "text/script/global_plasma_frigate.h"

    ScriptEntry PlasmaFrigate_Global_GruntFlagA
    ScriptEntry PlasmaFrigate_Global_GruntFlagB
    ScriptEntry PlasmaFrigate_Global_GruntMovePokemon
    ScriptEntry PlasmaFrigate_Global_GruntPokerus
    ScriptEntry PlasmaFrigate_Global_GruntTrainer
    ScriptEntry PlasmaFrigate_Global_FemaleGruntPokerus
    ScriptEntry PlasmaFrigate_Global_FemaleGruntBattle
    ScriptEntry PlasmaFrigate_Global_Trigger1
    ScriptEntry PlasmaFrigate_Global_Trigger2
    ScriptEntry PlasmaFrigate_Global_Trigger3
    ScriptEntry PlasmaFrigate_Global_Trigger4
    ScriptEntry PlasmaFrigate_Global_Trigger5
    ScriptEntry PlasmaFrigate_Global_Trigger6
    ScriptEntry PlasmaFrigate_Global_Trigger7
    ScriptEntry PlasmaFrigate_Global_Trigger8
    ScriptEntry PlasmaFrigate_Global_Trigger9
    ScriptEntry PlasmaFrigate_Global_Trigger10
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0
    WorkSetConst 0x8023, 0
    WorkSetConst 0x8024, 0
    WorkSetConst 0x8025, 0

PlasmaFrigate_Global_Trigger1:
    ActorsPauseAll
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x8b
    .byte 0x00
    .byte 0xae
    .byte 0x01
    .byte 0x64
    .byte 0x00
    VMHalt
    .byte 0x20
    .byte 0x0b
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x64
    .byte 0x00
    VMHalt
    .byte 0x3e
    .byte 0x0b
    .byte 0x00
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0xff
    .byte 0x00
    .byte 0x06
    .byte 0x0b
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x68
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x09
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x0a
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x16
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x27
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x4f
    .byte 0x02
    VMHalt
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3c
    .byte 0x00
    .byte 0x00
    .byte 0x04
    VMNop
    VMHalt
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xae
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x64
    .byte 0x0a
    VMNop
    ActorMessage MSGFILE_SCRIPT, 0x8022, 2, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_GRUNT_A_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_1_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_Trigger2:
    ActorsPauseAll
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x07
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x8b
    .byte 0x00
    .byte 0xb0
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x77
    .byte 0x0a
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x9d
    .byte 0x0a
    .byte 0x00
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0xff
    .byte 0x00
    .byte 0x6d
    .byte 0x0a
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x68
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x09
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x03
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x16
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x4f
    .byte 0x02
    .byte 0x04
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3c
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x06
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xb0
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0xc3
    .byte 0x09
    VMNop
    ActorMessage MSGFILE_SCRIPT, 0x8022, 4, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_GRUNT_B_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_2_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_Trigger3:
    ActorsPauseAll
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x0d
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x8b
    .byte 0x00
    SpawnMovePokemonIfInactive 100
    VMReturn
    .byte 0xde
    .byte 0x09
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x64
    .byte 0x00
    VMReturn
    .byte 0xfc
    .byte 0x09
    .byte 0x00
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0xff
    .byte 0x00
    .byte 0xc4
    .byte 0x09
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x68
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x09
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x1b
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x16
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x27
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x4f
    .byte 0x02
    VMReturn
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3c
    .byte 0x00
    .byte 0x00
    .byte 0x04
    VMStackAdd
    VMReturn
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xb2
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x22
    .byte 0x09
    VMNop
    ActorMessage MSGFILE_SCRIPT, 0x8022, 5, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_GRUNT_MOVE_POKEMON_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_3_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_Trigger4:
    ActorsPauseAll
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x13
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x8b
    .byte 0x00
    .byte 0xb3
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x3d
    .byte 0x09
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x5b
    .byte 0x09
    .byte 0x00
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0xff
    .byte 0x00
    .byte 0x23
    .byte 0x09
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x68
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x09
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x1b
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x16
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x27
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x4f
    .byte 0x02
    .byte 0x07
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3c
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x12
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xb3
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x81
    .byte 0x08
    VMNop
    ActorMessage MSGFILE_SCRIPT, 0x8022, 7, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_GRUNT_POKERUS_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_4_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_Trigger5:
    ActorsPauseAll
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x1a
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x8b
    .byte 0x00
    .byte 0xb6
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x94
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0xba
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0xff
    .byte 0x00
    .byte 0x8a
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x68
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x09
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x03
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x16
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x4f
    .byte 0x02
    .byte 0x01
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3c
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x19
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xb6
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0xe0
    .byte 0x07
    VMNop
    ActorMessage MSGFILE_SCRIPT, 0x8022, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_FEMALE_GRUNT_POKERUS_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_5_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_Trigger6:
    ActorsPauseAll
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x68
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x27
    .byte 0x00
    .byte 0x25
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xb9
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x17
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0xff
    .byte 0x00
    .byte 0xcf
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x4f
    VMHalt
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3c
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xb9
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x5c
    .byte 0x07
    VMNop
    ActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_GRUNT_A_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_1_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_Trigger7:
    ActorsPauseAll
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x07
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x68
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x27
    .byte 0x00
    .byte 0x25
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xba
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x93
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0xff
    .byte 0x00
    .byte 0x4b
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x4f
    VMHalt
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3c
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x06
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xba
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0xd8
    .byte 0x06
    VMNop
    ActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_GRUNT_B_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_2_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_Trigger8:
    ActorsPauseAll
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x0d
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x68
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x27
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xbb
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x0f
    .byte 0x07
    .byte 0x00
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0xff
    .byte 0x00
    .byte 0xd7
    .byte 0x06
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x4f
    VMHalt
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3c
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x0c
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xbb
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x54
    .byte 0x06
    VMNop
    ActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_GRUNT_MOVE_POKEMON_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_3_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_Trigger9:
    ActorsPauseAll
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x13
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x68
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x26
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xbc
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x8b
    .byte 0x06
    .byte 0x00
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0xff
    .byte 0x00
    .byte 0x5b
    .byte 0x06
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x4f
    .byte 0x02
    .byte 0x01
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3c
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x12
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xbc
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0xd0
    VMReturn
    .byte 0x00
    ActorMessage MSGFILE_SCRIPT, 0x8022, 1, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_GRUNT_POKERUS_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_4_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_Trigger10:
    ActorsPauseAll
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x1a
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x68
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x26
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xc2
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x07
    .byte 0x06
    .byte 0x00
    .byte 0x00
    .byte 0x64
    .byte 0x00
    .byte 0xff
    .byte 0x00
    .byte 0xd7
    VMReturn
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x4f
    VMHalt
    .byte 0x00
    .byte 0x24
    .byte 0x80
    .byte 0x25
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3c
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x19
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xc2
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x4c
    VMReturn
    .byte 0x00
    ActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_FEMALE_GRUNT_POKERUS_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_5_STATE, 1
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_GruntFlagA:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x01
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x10
    .byte 0x00
    .byte 0x5c
    .byte 0x01
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x8e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x09
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x17
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x14
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xae
    .byte 0x01
    .byte 0x64
    .byte 0x00
    VMHalt
    .byte 0x63
    VMReturn
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x1e
    .byte 0x00
    .byte 0x0e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xb9
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x4f
    VMReturn
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3d
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x09
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x17
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x0e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xae
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x1e
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xb9
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x8d
    .byte 0x04
    VMNop
    ParentActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_GRUNT_A_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_1_STATE, 1
    VMJump L_06EE
    ParentActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_06EE:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_GruntFlagB:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x07
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x10
    .byte 0x00
    .byte 0x5d
    .byte 0x01
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x8e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x09
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x17
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x14
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xb0
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x92
    .byte 0x04
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x1e
    .byte 0x00
    .byte 0x0e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xba
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x7e
    .byte 0x04
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3d
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x06
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x09
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x17
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x0e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xb0
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x1e
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xba
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0xbc
    .byte 0x03
    VMNop
    ParentActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_GRUNT_B_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_2_STATE, 1
    VMJump L_07BF
    ParentActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_07BF:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_GruntMovePokemon:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x0d
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x10
    .byte 0x00
    .byte 0x5e
    .byte 0x01
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x8e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x09
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x17
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x14
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    SpawnMovePokemonIfInactive 100
    VMReturn
    .byte 0xc1
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x1e
    .byte 0x00
    .byte 0x0e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xbb
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0xad
    .byte 0x03
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3d
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x0c
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x09
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x17
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x0e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xb2
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x1e
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xbb
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0xeb
    VMHalt
    .byte 0x00
    ParentActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_GRUNT_MOVE_POKEMON_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_3_STATE, 1
    VMJump L_0890
    ParentActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0890:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_GruntPokerus:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x13
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x10
    .byte 0x00
    .byte 0x5f
    .byte 0x01
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x8e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x09
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x17
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x14
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xb3
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x07
    .byte 0x00
    .byte 0xf0
    VMHalt
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x1e
    .byte 0x00
    .byte 0x0e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xbc
    .byte 0x01
    .byte 0x64
    PokemonPartyCheckPokerus 56320
    VMHalt
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3d
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x12
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x09
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x17
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x0e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xb3
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x1e
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xbc
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    .byte 0x1a
    VMHalt
    .byte 0x00
    ParentActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_GRUNT_POKERUS_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_4_STATE, 1
    VMJump L_0961
    ParentActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0961:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_GruntTrainer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Tee hee hee... A Trainer who battles\nlooking for the password.[f000]븁\u0000\nEven if you win a battle,\nyou won't necessarily get the answer.[f000]븁\u0000\nYou might get something else, though."
    ParentActorMessage MSGFILE_SCRIPT, GlobalPlasmaFrigate_Text_TeeHeeHeeTrainer, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_FemaleGruntPokerus:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    .byte 0xe0
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x28
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x1a
    .byte 0x00
    .byte 0x26
    .byte 0x00
    .byte 0x22
    .byte 0x80
    .byte 0x21
    .byte 0x80
    .byte 0x10
    .byte 0x00
    .byte 0x61
    .byte 0x01
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x8e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x09
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x17
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x14
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xb6
    .byte 0x01
    .byte 0x64
    PokemonPartyCheckPokerus 768
    VMHalt
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x1e
    .byte 0x00
    .byte 0x0e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x8b
    .byte 0x00
    .byte 0xc2
    .byte 0x01
    .byte 0x64
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0xef
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x65
    .byte 0x00
    .byte 0x3d
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x19
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x3f
    .byte 0x00
    .byte 0x09
    .byte 0x00
    .byte 0x20
    .byte 0x80
    .byte 0x08
    .byte 0x00
    .byte 0x17
    .byte 0x00
    .byte 0x11
    .byte 0x00
    .byte 0x01
    .byte 0x00
    .byte 0x1f
    .byte 0x00
    .byte 0xff
    .byte 0x0e
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xb6
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x1e
    .byte 0x00
    .byte 0x08
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x85
    .byte 0x00
    .byte 0xc2
    .byte 0x01
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x00
    .byte 0x04
    .byte 0x00
    BMSetVisible 0, 61, 1024, 0x8022
    VMNop
    VMNop
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_FEMALE_GRUNT_POKERUS_DEFEATED
    WorkSetConst EVENT_WORK_PLASMA_FRIGATE_GRUNT_TRIGGER_SET_5_STATE, 1
    VMJump L_0A4E
    ParentActorMessage MSGFILE_SCRIPT, 0x8022, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0A4E:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

PlasmaFrigate_Global_FemaleGruntBattle:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    .byte 0xed
    .byte 0x03
    .byte 0x21
    .byte 0x80
    GameGetVersion 0x8020
    WorkSetConst 0x8022, 32
    WorkAdd 0x8022, 0x8021
    VMStackPushFlag EVENT_FLAG_PLASMA_FRIGATE_FEMALE_GRUNT_BATTLE_STARTED
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B3B
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0AAA
    TrainerBGMPlayPush TRAINER_TEAM_PLASMA_GRUNT_24
    ActorCommandExec 0, PlasmaFrigate_Movement_FemaleGruntBattle_Npc0
    ActorCommandWait
    VMJump L_0AB8

L_0AAA:
    TrainerBGMPlayPush TRAINER_TEAM_PLASMA_GRUNT_36
    ActorCommandExec 1, PlasmaFrigate_Movement_FemaleGruntBattle_Npc0
    ActorCommandWait

L_0AB8:
    // "Team Plasma: I have what you want![f000]븁\u0000\nBut if you want it...\nYou know, don't you? Battle me![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPlasmaFrigate_Text_TeamPlasmaHaveWhat, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8020
    VMStackPushConst 23
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0AE5
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_24, 0, 0
    VMJump L_0AED

L_0AE5:
    CallTrainerBattle TRAINER_TEAM_PLASMA_GRUNT_36, 0, 0

L_0AED:
    VMCall L_0B4F
    // "Phew!\nYou're good![f000]븁\u0000\nI'll give you this, then![f000]븁\u0000"
    ParentActorMessage MSGFILE_SCRIPT, GlobalPlasmaFrigate_Text_PhewYoureGoodIll, 0, 0
    MessageWindowCloseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    WorkSet 0x8000, 633
    WorkSet 0x8001, 1
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpace)
    VMStackPop 0x8001
    VMStackPop 0x8000
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_FEMALE_GRUNT_DEFEATED
    // "With the Plasma Card,\nyou can enter the password![f000]븁\u0000\nDo the rest by yourself."
    ParentActorMessage MSGFILE_SCRIPT, GlobalPlasmaFrigate_Text_PlasmaCardCanEnter, 0, 0
    LastKeyWait
    MessageWindowCloseAll
    FlagSet EVENT_FLAG_PLASMA_FRIGATE_FEMALE_GRUNT_BATTLE_STARTED
    VMJump L_0B49

L_0B3B:
    // "With the Plasma Card,\nyou can enter the password![f000]븁\u0000\nDo the rest by yourself."
    ParentActorMessage MSGFILE_SCRIPT, GlobalPlasmaFrigate_Text_PlasmaCardCanEnter, 0, 0
    LastKeyWait
    MessageWindowCloseAll

L_0B49:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

L_0B4F:
    TrainerBattleIsVictory 0x8010
    VMStackPush 0x8010
    VMStackPushConst 1
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0B6E
    CallTrainerBattleEnd
    VMJump L_0B70

L_0B6E:
    CallTrainerLose

L_0B70:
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
    Move MOVEMENT_STAY_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd

PlasmaFrigate_Movement_FemaleGruntBattle_Npc0:
    Move MOVEMENT_SET_ANIM10_3, 1
    MoveEnd
