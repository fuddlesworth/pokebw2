#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_H

// The parts of the Xtransceiver's calls with the game's characters (overlay 259), one per file of the ROM's
// "local_tvt_*.c". Every name here is ours

#include "types.h"
#include "communication/xtransceiver/local/call_data.h"
#include "communication/xtransceiver/local/call_mode.h"
#include "communication/xtransceiver/local/call_select.h"
#include "communication/xtransceiver/local/character.h"
#include "communication/xtransceiver/local/common.h"
#include "communication/xtransceiver/local/graphic.h"
#include "communication/xtransceiver/local/message.h"
#include "communication/xtransceiver/local/person.h"
#include "communication/xtransceiver/local/person_cheren.h"
#include "communication/xtransceiver/local/person_doctor.h"
#include "communication/xtransceiver/local/person_mother.h"
#include "communication/xtransceiver/local/person_rival.h"
#include "communication/xtransceiver/local/person_secret.h"
#include "communication/xtransceiver/local/person_support.h"
#include "communication/xtransceiver/local/script_mode.h"
#include "communication/xtransceiver/local/util.h"
#include "communication/xtransceiver/xtransceiver.h"
#include "gfl/graphics/cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/message.h"
#include "gfl/string.h"
#include "gfl/tcb.h"
#include "save/player_info.h"
#include "struct_decls.h"
#include "system/save_data/save_control.h"
#include "system/ui/gf_font.h"
#include "system/ui/print_system.h"

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_H
