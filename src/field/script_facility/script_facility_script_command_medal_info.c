// The ROM names this file scrcmd_medalinfo.c.
#include "types.h"
#include "app/medal_box/medal_box_medal_info_beacon.h"
#include "field/join_avenue/join_avenue.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "field/script_facility/script_facility_script_command_join_avenue.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"

// The Join Avenue's command that shows a visitor's medals

static void JoinAvenueCommand_FreeMedalInfo(void *arg);
static JoinAvenueFieldPerson *JoinAvenueCommand_GetMedalPerson(Field *field, FieldScriptEnv *env);

BOOL ScriptCommand_Medalinfo_ShowMedalInfo(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    Field *field = GSYS_GetField(gsys);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    MedalInfoParam *param = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(MedalInfoParam), TRUE, "scrcmd_medalinfo.c", 88);
    JoinAvenueFieldPerson *person = JoinAvenueCommand_GetMedalPerson(field, env);
    u16 date = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_MEDAL_DATE, NULL);
    u16 name[8];
    u16 medal;
    u16 medalCount;
    u16 rank;

    JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_NAME, name);
    medal = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_LAST_MEDAL, NULL);
    medalCount = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_MEDAL_COUNT, NULL);
    rank = JoinAvenuePerson_GetParam(person, JOIN_AVENUE_PARAM_MEDAL_RANK, NULL);
    param->nameBuf = GFL_StringBufCreate(8, HEAPID_GAME_EVENT);
    GFL_StringBufLoadString(param->nameBuf, name);
    param->name = param->nameBuf;
    param->medal = medal;
    param->year = (date >> 9) & 0x7f;
    param->month = (date >> 5) & 0xf;
    param->day = date & 0x1f;
    param->medalCount = medalCount;
    param->rank = rank;
    param->parentHeapId = 1;
    param->mode = 0;
    param->gameData = gameData;
    param->gsys = gsys;
    ScriptWork_CallEvent(work, EventFieldSubprocessTransition_CreateWithCallback(
                                   gsys, field, OVERLAY_MEDAL_INFO, &MedalInfo_ProcFunctions, param,
                                   JoinAvenueCommand_FreeMedalInfo, param));
    return TRUE;
}

static void JoinAvenueCommand_FreeMedalInfo(void *arg) {
    MedalInfoParam *param = arg;

    GFL_StringBufFree(param->nameBuf);
    GFL_HeapFree(param);
}

static JoinAvenueFieldPerson *JoinAvenueCommand_GetMedalPerson(Field *field, FieldScriptEnv *env) {
    JoinAvenuePeople *people = NULL;

    if (Field_CheckGimmickWorkPassword(field, 0)) {
        people = JoinAvenueField0_GetPeople(field);
    } else if (Field_CheckGimmickWorkPassword(field, 1)) {
        people = JoinAvenueField_GetPeople(field);
    }
    return JoinAvenueSystem_GetScriptPerson(env, people);
}
