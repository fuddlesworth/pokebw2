#ifndef POKEBW2_CONSTANTS_MOVE_CODES_H
#define POKEBW2_CONSTANTS_MOVE_CODES_H

// The actors' move codes, which the zone events give each NPC (ZoneNPC.moveCode, swan's MoveCode, the events'
// "movement") and scripts and the code set: each picks the functions of its record in field_actor_movedata.c's
// ACTOR_MOVE_CODE_FUNCTION_TABLES, named after its init function. Directions are the ways an actor turns or walks
// among: TURN_RANDOM_* turn to one at random, WALK_RANDOM_* walk a step in one, ROUTE_* walk the four in order and
// back to the start, and LOOP_* walk them around a loop, which turns back along its reverse loop where the event type
// says. Copies that the code tells apart only by their numbers are numbered
#define MOVE_CODE_NONE 0
// Its functions are MOVE_CODE_NONE's
#define MOVE_CODE_1 1
#define MOVE_CODE_TURN_RANDOM 2
#define MOVE_CODE_WALK_RANDOM 3
#define MOVE_CODE_WALK_RANDOM_UP_DOWN 4
#define MOVE_CODE_WALK_RANDOM_LEFT_RIGHT 5
#define MOVE_CODE_TURN_RANDOM_UP_LEFT 6
#define MOVE_CODE_TURN_RANDOM_UP_RIGHT 7
#define MOVE_CODE_TURN_RANDOM_DOWN_LEFT 8
#define MOVE_CODE_TURN_RANDOM_DOWN_RIGHT 9
#define MOVE_CODE_TURN_RANDOM_UP_DOWN_LEFT 10
#define MOVE_CODE_TURN_RANDOM_UP_DOWN_RIGHT 11
#define MOVE_CODE_TURN_RANDOM_UP_LEFT_RIGHT 12
#define MOVE_CODE_TURN_RANDOM_DOWN_LEFT_RIGHT 13
#define MOVE_CODE_FACE_UP 14
#define MOVE_CODE_FACE_DOWN 15
#define MOVE_CODE_FACE_LEFT 16
#define MOVE_CODE_FACE_RIGHT 17
// Turn up, left, down and right, and up, right, down and left, each a while after the last
#define MOVE_CODE_SPIN_COUNTERCLOCKWISE 18
#define MOVE_CODE_SPIN_CLOCKWISE 19
#define MOVE_CODE_WALK_BACK_AND_FORTH 20
#define MOVE_CODE_ROUTE_UP_RIGHT_LEFT_DOWN 21
#define MOVE_CODE_ROUTE_RIGHT_LEFT_DOWN_UP 22
#define MOVE_CODE_ROUTE_DOWN_UP_RIGHT_LEFT 23
#define MOVE_CODE_ROUTE_LEFT_DOWN_UP_RIGHT 24
#define MOVE_CODE_ROUTE_LEFT_RIGHT_DOWN_UP 25
// Its directions are the code before's
#define MOVE_CODE_ROUTE_LEFT_RIGHT_DOWN_UP_2 26
#define MOVE_CODE_ROUTE_DOWN_UP_LEFT_RIGHT 27
#define MOVE_CODE_ROUTE_RIGHT_DOWN_UP_LEFT 28
#define MOVE_CODE_ROUTE_LEFT_UP_DOWN_RIGHT 29
#define MOVE_CODE_ROUTE_UP_DOWN_RIGHT_LEFT 30
#define MOVE_CODE_ROUTE_RIGHT_LEFT_UP_DOWN 31
#define MOVE_CODE_ROUTE_DOWN_RIGHT_LEFT_UP 32
#define MOVE_CODE_ROUTE_RIGHT_UP_DOWN_LEFT 33
#define MOVE_CODE_ROUTE_UP_DOWN_LEFT_RIGHT 34
#define MOVE_CODE_ROUTE_LEFT_RIGHT_UP_DOWN 35
#define MOVE_CODE_ROUTE_DOWN_LEFT_RIGHT_UP 36
#define MOVE_CODE_LOOP_UP_LEFT_DOWN_RIGHT 37
#define MOVE_CODE_LOOP_DOWN_RIGHT_UP_LEFT 38
#define MOVE_CODE_LOOP_LEFT_DOWN_RIGHT_UP 39
#define MOVE_CODE_LOOP_RIGHT_UP_LEFT_DOWN 40
#define MOVE_CODE_LOOP_UP_RIGHT_DOWN_LEFT 41
#define MOVE_CODE_LOOP_DOWN_LEFT_UP_RIGHT 42
#define MOVE_CODE_LOOP_LEFT_UP_RIGHT_DOWN 43
#define MOVE_CODE_LOOP_RIGHT_DOWN_LEFT_UP 44
#define MOVE_CODE_TURN_RANDOM_UP_DOWN 45
#define MOVE_CODE_TURN_RANDOM_LEFT_RIGHT 46
// No functions: its slot of the table is NULL
#define MOVE_CODE_2F 47
// The partner that walks behind the player (pair_sys.c)
#define MOVE_CODE_FOLLOW_PLAYER 48
// Turns clockwise to its first direction, then back the other way
#define MOVE_CODE_SWING 49
// Walks after the other Trainer of its pair
#define MOVE_CODE_FOLLOW_PAIRED_TRAINER 50
// Hidden under the hiding effect until it sees the player, the first and the last with the effect's kind 0, the others
// with kind 1
#define MOVE_CODE_HIDE_33 51
#define MOVE_CODE_HIDE_34 52
#define MOVE_CODE_HIDE_35 53
#define MOVE_CODE_HIDE_36 54
// Turns the way the player walks; the four of each differ only by a number that their init ignores
#define MOVE_CODE_TURN_WITH_PLAYER_0 55
#define MOVE_CODE_TURN_WITH_PLAYER_1 56
#define MOVE_CODE_TURN_WITH_PLAYER_2 57
#define MOVE_CODE_TURN_WITH_PLAYER_3 58
#define MOVE_CODE_TURN_WITH_PLAYER_FLAG_0 59
#define MOVE_CODE_TURN_WITH_PLAYER_FLAG_1 60
#define MOVE_CODE_TURN_WITH_PLAYER_FLAG_2 61
#define MOVE_CODE_TURN_WITH_PLAYER_FLAG_3 62
#define MOVE_CODE_WALL_WALK_LEFT_HAND 63
#define MOVE_CODE_WALL_WALK_RIGHT_HAND 64
#define MOVE_CODE_WALL_WALK_LEFT_HAND_REVERSING 65
#define MOVE_CODE_WALL_WALK_RIGHT_HAND_REVERSING 66
// MOVE_CODE_WALK_RANDOM_LEFT_RIGHT that walks into all but the collisions of the first kind
#define MOVE_CODE_WALK_RANDOM_LEFT_RIGHT_BUMP 67
// The other players' actors in a communication (field_comm_actor.c)
#define MOVE_CODE_COMM_ACTOR 68
// The move codes of the actors on rails. RAIL_STAY is the player's there
#define MOVE_CODE_RAIL_STAY 69
#define MOVE_CODE_RAIL_TURN_RANDOM 70
#define MOVE_CODE_RAIL_TURN_RANDOM_UP_LEFT 71
#define MOVE_CODE_RAIL_TURN_RANDOM_UP_RIGHT 72
#define MOVE_CODE_RAIL_TURN_RANDOM_DOWN_LEFT 73
#define MOVE_CODE_RAIL_TURN_RANDOM_DOWN_RIGHT 74
#define MOVE_CODE_RAIL_TURN_RANDOM_UP_DOWN_LEFT 75
#define MOVE_CODE_RAIL_TURN_RANDOM_UP_DOWN_RIGHT 76
#define MOVE_CODE_RAIL_TURN_RANDOM_UP_LEFT_RIGHT 77
#define MOVE_CODE_RAIL_TURN_RANDOM_DOWN_LEFT_RIGHT 78
#define MOVE_CODE_RAIL_TURN_RANDOM_UP_DOWN 79
#define MOVE_CODE_RAIL_TURN_RANDOM_LEFT_RIGHT 80
#define MOVE_CODE_RAIL_WALK_RANDOM 81
#define MOVE_CODE_RAIL_WALK_RANDOM_UP_DOWN 82
// Its init is the code before's
#define MOVE_CODE_RAIL_WALK_RANDOM_UP_DOWN_2 83
#define MOVE_CODE_RAIL_PATROL 84
// Hidden under the hiding effect of kind 2, whose sound is the fallen leaves' (SEQ_SE_OCHIBA_01)
#define MOVE_CODE_HIDE_LEAVES 85

#endif // POKEBW2_CONSTANTS_MOVE_CODES_H
