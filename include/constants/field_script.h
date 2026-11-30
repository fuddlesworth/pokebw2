#ifndef POKEBW2_CONSTANTS_FIELD_SCRIPT_H
#define POKEBW2_CONSTANTS_FIELD_SCRIPT_H

// Comparisons. VMStackCmp pops two values and pushes whether the one pushed first compares so with the other.
// VMJumpIf and VMCallIf test the comparison register, which WorkCmpConst and the other Cmp commands set
#define CMP_LT 0
#define CMP_EQ 1
#define CMP_GT 2
#define CMP_LE 3
#define CMP_GE 4
#define CMP_NE 5
// VMStackCmp only: whether either value or both are TRUE
#define CMP_OR 6
#define CMP_AND 7
// VMJumpIf only: jump when the popped value is not 1, instead of testing the comparison register.
// Comparisons push 1 for true and 0 for false.
#define CMP_STACK 0xFF

// Script variables. Arguments that take a value can take a variable instead
#define VARS_START 0x4000       // saved event work
#define LOCAL_VARS_START 0x8000 // work of the script
#define VARS_END 0xC000

// The text file of the script, instead of a file of the script message archive
#define MSGFILE_SCRIPT 0x400

// The kinds of a zone's map scripts (MapScript), by when they run: script_system.c's FieldScript_CallOnZoneInit on
// entering the zone, FieldScript_CallOnZoneNewLoad and FieldScript_CallOnZoneReload as map.c sets the field up, by its
// status's new load flag; and the table of conditions (MapScriptConditions), whose script runs when its variable has
// its value (FieldScript_CheckSceneChangeEvent)
#define MAP_SCRIPT_CONDITIONS 1
#define MAP_SCRIPT_ON_ZONE_INIT 2
#define MAP_SCRIPT_ON_ZONE_NEW_LOAD 3
#define MAP_SCRIPT_ON_ZONE_RELOAD 4

#endif // POKEBW2_CONSTANTS_FIELD_SCRIPT_H
