#include "asm/field_script.inc"
#include "text/script/bridge_gate_gate_8.h"

    ScriptEntry BridgeGateGate8_Init_Load
    ScriptEntry BridgeGateGate8_Event_Placeholder
    ScriptEntry BridgeGateGate8_Bg_MarineTubeSign
    ScriptEntry BridgeGateGate8_Npc_GateAttendant
    ScriptEntry BridgeGateGate8_Trigger_JanitorCleaning
    ScriptEntry BridgeGateGate8_Npc_Janitor
    ScriptEntry BridgeGateGate8_Npc_Lady
    ScriptEntriesEnd
    WorkSetConst 0x8020, 0
    WorkSetConst 0x8021, 0
    WorkSetConst 0x8022, 0

BridgeGateGate8_Init_Load:
    VMHalt

BridgeGateGate8_Npc_GateAttendant:
    ActorsPauseAll
    VMStackPush EVENT_WORK_BRIDGE_GATE_8_JANITOR_CLEANING_STATE
    VMStackPushConst 0
    VMStackCmp CMP_EQ
    VMJumpIf CMP_STACK, L_0061
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Marine Tube is just ahead.[f000]븁\u0000\nBut please wait for a little bit longer.\nJust a little bit..."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate8_Text_MarineTubeJustAhead, 0, 0
    LastKeyWait
    ActorMessageClose
    VMJump L_0075

L_0061:
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Marine Tube is ahead!\nPlease enjoy the stunning scenery!"
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate8_Text_MarineTubeAheadPlease, 0, 0
    LastKeyWait
    ActorMessageClose

L_0075:
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate8_Npc_Lady:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "I moved here just to be the first person\nto go through the Marine Tube."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate8_Text_MovedHereJustFirst, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate8_Npc_Janitor:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "The Marine Tube.[f000]븁\u0000\nIt's an undersea tunnel, so to speak.\nDo you know how such tunnels are made?[f000]븁\u0000\nIt's quite simple!\nThey're built on land[f000]븀\u0000\nand then sunk into the sea![f000]븁\u0000\nWithout Pokémon, the construction\nwould've been impossible."
    ParentActorMessage MSGFILE_SCRIPT, BridgeGateGate8_Text_MarineTubeItsUndersea, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate8_Trigger_JanitorCleaning:
    ActorsPauseAll
    PlayerGetGPosition 0x8021, 0x8022
    ActorCommandExec 1, BridgeGateGate8_Movement_JanitorCleaning_Janitor_1
    ActorCommandWait
    WorkAdd 0x8021, 2
    ActorWalkRoute 1, 0x8021, 0x8022, 1, 4, 1
    ActorCommandWait
    // "Sorry, I'll be finished with the cleaning\nsoon. Please wait until then![f000]븁\u0000"
    ActorMessage MSGFILE_SCRIPT, BridgeGateGate8_Text_SorryIllFinishedCleaning, 1, 0, 0
    MessageWindowCloseAll
    ActorCommandExec 255, BridgeGateGate8_Movement_JanitorCleaning_Player
    ActorWalkRoute 1, 18, 8, 1, 4, 0
    ActorCommandWait
    ActorCommandExec 1, BridgeGateGate8_Movement_JanitorCleaning_Janitor_2
    ActorCommandWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0

BridgeGateGate8_Movement_JanitorCleaning_Janitor_1:
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_WALK_UP_4F, 2
    Move MOVEMENT_WALK_DOWN_4F, 2
    Move MOVEMENT_WALK_UP_4F, 2
    Move MOVEMENT_WALK_DOWN_4F, 1
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd

BridgeGateGate8_Event_Placeholder:
    ActorsPauseAll
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

BridgeGateGate8_Bg_MarineTubeSign:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    // "It's a sign that explains\nthe Marine Tube.[f000]븁\u0000"
    InfoMessage BridgeGateGate8_Text_ItsSignExplainsMarine, 2
    MessageWindowCloseAll
    FadeOutBlackQ
    FadeWait
    FieldClose
    CallPokedexDiploma 3, 0
    FieldOpen
    FadeInBlackQ
    FadeWait
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
    Move MOVEMENT_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_UP_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_RIGHT_8F, 1
    MoveEnd

BridgeGateGate8_Movement_JanitorCleaning_Player:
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

BridgeGateGate8_Movement_JanitorCleaning_Janitor_2:
    Move MOVEMENT_STAY_WALK_DOWN_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_LEFT_8F, 1
    MoveEnd
    Move MOVEMENT_STAY_WALK_RIGHT_8F, 1
    MoveEnd
    Move MOVEMENT_WALK_DOWN_6F, 1
    MoveEnd
    Move MOVEMENT_ELLIPSIS, 1
    MoveEnd
