#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_H

// The parts of the Xtransceiver's calls with the game's characters (overlay 259), one per file of the ROM's
// "local_tvt_*.c". Every name here is ours

#include "types.h"
#include "communication/xtransceiver/local/local_call_data.h"
#include "communication/xtransceiver/local/local_call_mode.h"
#include "communication/xtransceiver/local/local_call_select.h"
#include "communication/xtransceiver/local/local_character.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_graphic.h"
#include "communication/xtransceiver/local/local_message.h"
#include "communication/xtransceiver/local/local_person.h"
#include "communication/xtransceiver/local/local_person_cheren.h"
#include "communication/xtransceiver/local/local_person_doctor.h"
#include "communication/xtransceiver/local/local_person_mother.h"
#include "communication/xtransceiver/local/local_person_rival.h"
#include "communication/xtransceiver/local/local_person_secret.h"
#include "communication/xtransceiver/local/local_person_support.h"
#include "communication/xtransceiver/local/local_script_mode.h"
#include "communication/xtransceiver/local/local_util.h"
#include "communication/xtransceiver/xtransceiver.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_H
