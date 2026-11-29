#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_MESSAGE_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_MESSAGE_H

// Overlay 36's scrcmd_msg.c: the script commands of the message windows. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except our descriptive ones of command 0x230, the sub events'
// finish functions and the helpers swan has no name for

#include "types.h"
#include "field/script/script.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

// Where a script's message window opens: across the top or the bottom of the screen, AUTO away from the player for a
// balloon over an actor, and the balloons offset to the left or the right of their actor. The positions are stored as
// u8s (ActorMessageWindow_SetPositionActual)
enum {
    MESSAGE_WINDOW_POSITION_AUTO,
    MESSAGE_WINDOW_POSITION_TOP,
    MESSAGE_WINDOW_POSITION_BOTTOM,
    MESSAGE_WINDOW_POSITION_TOP_LEFT,
    MESSAGE_WINDOW_POSITION_BOTTOM_LEFT,
    MESSAGE_WINDOW_POSITION_TOP_RIGHT,
    MESSAGE_WINDOW_POSITION_BOTTOM_RIGHT,
};

// Where a balloon over an actor goes: the offset and window position of a MSG_WIN_POS_, and the position away from
// where the player stands
void ActorMessageWindow_GetBalloonOffset(const VecFx32 *pos, VecFx32 *offset, G3DCamera *g3dCamera, FieldCamera *camera,
                                         u8 windowPosition);
void ActorMessageWindow_GetBalloonTailParams(u32 windowPosition, u32 *type, u32 *tail);
u8 ActorMessageWindow_CalculationWindowPositionAuto(FieldActor *player, const VecFx32 *pos);
// Show a message, and have the script wait for it
BOOL CallFieldActorMessageDisplayStringBuf(VM *vm, FieldScriptEnv *env, StringBuf *message, u16 actorId, u16 pos,
                                           u32 frameType);
BOOL loadMessageBox(VM *vm, FieldScriptEnv *env, StringBuf *message, u32 frameType, u8 pos);

BOOL ScriptCommand_Message_SystemMessage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_SystemMessageAsync(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_MessageSetLoadingSpinner(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_SystemMessageClose(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_MoneyWindowDisplay(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_MoneyWindowUpdate(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_MoneyWindowClose(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_ActorMessage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_ParentActorMessage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_FunfestDisplaySalesmanMessage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_ActorMessageGendered(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_ActorMessageVersioned(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_ActorMessageClose(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_TrainerSayMessage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_InfoMessage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_ScreamMessage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_InfoMessageClose(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_MultiMessage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_MessageWindowCloseNumber(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_MessagePlaceSign(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_MessagePlaceSignFont4(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_MessagePlaceSignClose(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_CheckerMessage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_CheckerMessageClose(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_MessageWindowCloseAll(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_MessageWaitAdvance(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Message_MessageSetAutoscrolls(VM *vm, FieldScriptEnv *env);

// Close the windows when the script's sub events are finished, in FIELD_SCRIPT_SUB_EVENT_FINISH_FUNCS
BOOL FieldScriptSubEventFinish_SystemMessage(FinishScriptSubEventsWork *work, u32 *state);
BOOL FieldScriptSubEventFinish_ActorMessage(FinishScriptSubEventsWork *work, u32 *state);
BOOL FieldScriptSubEventFinish_InfoMessage(FinishScriptSubEventsWork *work, u32 *state);
BOOL FieldScriptSubEventFinish_MultiMessage(FinishScriptSubEventsWork *work, u32 *state);
BOOL FieldScriptSubEventFinish_Sign(FinishScriptSubEventsWork *work, u32 *state);
BOOL FieldScriptSubEventFinish_CheckerMessage(FinishScriptSubEventsWork *work, u32 *state);
BOOL ActorMessageWindow_CleanupAutoMode(FinishScriptSubEventsWork *work, u32 *state);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_MESSAGE_H
