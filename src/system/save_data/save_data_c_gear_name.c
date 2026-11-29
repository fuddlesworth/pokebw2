#include "types.h"
#include "constants/arc.h"
#include "constants/script_text_banks.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/save_data/save_data_c_gear.h"
#include "system/save_data/save_data_save_control.h"
#include "text/script/castelia_city_13.h"

// The word at the end of the C-Gear's save block, which c_gear_savedata.c owns: its initial state, "Awesome!" of the
// passerby survey's messages, and its accessors. The ROM has no string for the file, so the name is a guess.
// Block 0x20.

#define CGEAR_NAME_LENGTH 9

static u32 getNameSize(void);

static u32 getNameSize(void) {
    return CGEAR_NAME_LENGTH * sizeof(u16);
}

void CGearName_Init(u16 *name) {
    MessageData *messageData;
    StringBuf *str;

    MI_CpuFill8(name, 0, getNameSize());
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_CASTELIA_CITY_13,
                                            HEAPID_TAIL(HEAPID_SAVE_DATA));
    str = GFL_MessageDataLoadStringBufferNew(messageData, CasteliaCity13_Text_Awesome);
    GFL_StringBufStoreString(str, name, CGEAR_NAME_LENGTH);
    GFL_StringBufFree(str);
    GFL_MessageDataFree(messageData);
}

u16 *CGearName_GetFromSave(SaveControl *save) {
    CGearSave *cgear = SaveControl_GetBlockPtr(save, SAVE_BLOCK_CGEAR);

    return cgear->name;
}

void CGearName_Set(u16 *dest, StringBuf *name) {
    GFL_StringBufStoreString(name, dest, CGEAR_NAME_LENGTH);
}

const u16 *CGearName_Get(u16 *name) {
    return name;
}
