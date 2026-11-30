#include "asm/field_script.inc"
#include "text/script/p2_laboratory.h"

    ScriptEntry P2Laboratory_Npc_PlasmaGrunt
    ScriptEntriesEnd

P2Laboratory_Npc_PlasmaGrunt:
    ActorsPauseAll
    SEPlay SEQ_SE_MESSAGE
    ActorSetEyeToEye
    // "Oh... It's just you...[f000]븁\u0000\nNeither Ghetsis nor Colress\nchanged me...[f000]븁\u0000\nI guess I'm the only one\nwho can change myself..."
    ParentActorMessage MSGFILE_SCRIPT, P2Laboratory_Text_OhItsJustNeither, 0, 0
    LastKeyWait
    ActorMessageClose
    FinishAllEvents
    ActorsUnpauseAll
    VMHalt
    .balign 4, 0
