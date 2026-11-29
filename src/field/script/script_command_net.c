// The script commands of the network: the game communication's status, the Wi-Fi friend list's state, and starting
// the Wi-Fi Club, the GTS and GTS negotiations from their overlays. The ROM has no name for the file; scrcmd_net.c
// is descriptive. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except our
// descriptive ones of commands 0x15B and 0x15C.
#include "types.h"
#include "communication/gts/gts_event_gts_negotiation.h"
#include "communication/world_trade/world_trade_event_world_trade.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "field/script/script_command_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/net/net_wifi_list.h"
#include "wifi/wifi_event_wifi_club.h"

BOOL ScriptCommand_Net_GameCommGetStatus(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 *result = ScriptReadVar(vm, env);

    *result = Field_GetCommKind(GSYS_GetGameCommSystem(gsys));
    return TRUE;
}

BOOL ScriptCommand_Net_WifiListHasValidProfile(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);

    *result = WifiList_HasValidProfile(GameData_GetWifiList(FieldScriptEnv_GetGameData(env)));
    return FALSE;
}

BOOL ScriptCommand_Net_WifiListCountFriends(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);

    *result = WifiList_CountFriends(GameData_GetWifiList(FieldScriptEnv_GetGameData(env)));
    return FALSE;
}

BOOL ScriptCommand_Net_NetConnectWiFiClub(VM *vm, FieldScriptEnv *env) {
    EventWifiClubArgs args;
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    args.field = GSYS_GetField(gsys);
    args.useTransitions = FALSE;
    ScriptWork_CallEvent(work,
                         GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(8), EventWifiClub_CreateFromArgs, &args));
    return TRUE;
}

BOOL ScriptCommand_Net_NetConnectGTS(VM *vm, FieldScriptEnv *env) {
    EventWorldTradeArgs args;
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    args.field = GSYS_GetField(gsys);
    args.unused = 0;
    ScriptWork_CallEvent(work,
                         GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(4), EventWorldTrade_CreateFromArgs, &args));
    return TRUE;
}

BOOL ScriptCommand_Net_NetConnectGTSNegotiation(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    ScriptWork_CallEvent(work, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(1), EventGtsNegotiation_CreateFromArgs,
                                                               GSYS_GetField(gsys)));
    return TRUE;
}
