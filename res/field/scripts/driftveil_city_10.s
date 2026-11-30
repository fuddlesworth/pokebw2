#include "asm/field_script.inc"
#include "text/script/driftveil_city_10.h"

    ScriptEntry DriftveilCity10_Npc_Gentleman
    ScriptEntry DriftveilCity10_Npc_RichBoy
    ScriptEntriesEnd

DriftveilCity10_Npc_Gentleman:
    ActorsPauseAll
    VMStackPush 0x8000
    VMStackPush 0x8001
    VMStackPush 0x8002
    VMStackPush 0x8003
    VMStackPush 0x8004
    VMStackPush 0x8005
    VMStackPush 0x8006
    WorkSet 0x8000, 541
    WorkSet 0x8001, 1
    WorkSet 0x8002, 318
    WorkSet 0x8003, 0
    WorkSet 0x8004, 1
    WorkSet 0x8005, 1
    RTGetTextFile 0x8006
    RTCallGlobal SCRIPT_ID(ItemGet_Global_CheckSpaceFlag)
    VMStackPop 0x8006
    VMStackPop 0x8005
    VMStackPop 0x8004
    VMStackPop 0x8003
    VMStackPop 0x8002
    VMStackPop 0x8001
    VMStackPop 0x8000
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt

DriftveilCity10_Npc_RichBoy:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Balloon! Balloon! Balloon!\nXtransceiver minigames![f000]븁\u0000\nMy elegant hobby is\nminigames on the Xtransceiver!"
    ParentActorMessage MSGFILE_SCRIPT, DriftveilCity10_Text_BalloonBalloonBalloonXtransceiver, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
