#include "types.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "pml/pml_species_names.h"

// The species names' message data, which stays loaded. The file's name is a guess: the ROM has no string for it

// The original has this in .data, as an explicit zero
#pragma explicit_zero_data on
MessageData *g_PMLSpeciesNamesResident = NULL;
#pragma explicit_zero_data reset

void PML_SpeciesNamesResidentInit(HeapID heapId) {
    g_PMLSpeciesNamesResident = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_SPECIES_NAMES, heapId);
}
