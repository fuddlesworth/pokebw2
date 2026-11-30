#include "asm/field_script.inc"
#include "text/script/route_gate_gate.h"

    ScriptEntry RouteGateGate_Bg_BulletinBoard
    ScriptEntry RouteGateGate_Npc_GateAttendant
    ScriptEntry RouteGateGate_Npc_Backpacker
    ScriptEntry RouteGateGate_Npc_AceTrainer
    ScriptEntriesEnd

RouteGateGate_Bg_BulletinBoard:
    ActorsPauseAll
    GimmickGateViewBoard 36
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RouteGateGate_Npc_GateAttendant:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "This electric bulletin board has been\npitch black for a really long time."
    ParentActorMessage MSGFILE_SCRIPT, RouteGateGate_Text_ElectricBulletinBoardHas, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RouteGateGate_Npc_Backpacker:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "One thing I learned during my travels\nis that home is a really nice place, too![f000]븀\u0000\nFunny--before I set off, I absolutely[f000]븀\u0000\ncouldn't wait to leave..."
    ParentActorMessage MSGFILE_SCRIPT, RouteGateGate_Text_OneThingLearnedDuring, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

RouteGateGate_Npc_AceTrainer:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "My Pokémon just love to battle![f000]븁\u0000\nI'm absolutely worn out...\nSo I'm resting here..."
    ParentActorMessage MSGFILE_SCRIPT, RouteGateGate_Text_PokemonJustLoveBattle, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
