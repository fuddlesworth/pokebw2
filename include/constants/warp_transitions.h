#ifndef POKEBW2_CONSTANTS_WARP_TRANSITIONS_H
#define POKEBW2_CONSTANTS_WARP_TRANSITIONS_H

// A warp's transition type, which picks the events that take the player out through it and in at the other end
// (entrance_camera.c) and how it is taken (fieldmap_event.c): stepped on (NONE, WARP_PAD, GATE), walked off from where
// the player stands (MAT) or walked into from the tile before it (the rest)

// No entrance: a map change to a position, and the one warp of the Pokémon League's entrance
#define WARP_TRANSITION_NONE 0
// A warp the player stands on and walks off the map from, such as a building's exit mat
#define WARP_TRANSITION_MAT 1
// The player walks one tile into the warp and one tile out of the other end. The code treats WALK_IN_2 alike; the
// maps use it between a house's floors and between some of the towers' and caves'
#define WARP_TRANSITION_WALK_IN_2 2
// A building's door, which opens for the player
#define WARP_TRANSITION_DOOR 3
#define WARP_TRANSITION_WALK_IN 4
// The warp pads that spin the player away and down, as EventMapChangeWarpPad_Create's map change
#define WARP_TRANSITION_WARP_PAD 5
// The way through a gate, from one of its halves to the other, with a fade and a sound
#define WARP_TRANSITION_GATE 6
// The first of the entrances with an entrance camera, each with its file of archive 0xb1 from here
// (ENTRANCE_CAMERA_* of generated/entrance_cameras.txt)
#define WARP_TRANSITION_CAMERA 7

#endif // POKEBW2_CONSTANTS_WARP_TRANSITIONS_H
