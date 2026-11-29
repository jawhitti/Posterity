// Wumpus.hpp
//This file contains all the #defines for WUMPUS.CPP

//Size of the board
#define CELLSX 10
#define CELLSY 10
//Size of the bitmaps (CSIZE x CSIZE)
#define CSIZE 32
//Number of warning spots before wumpus
#define NUMSPOTS 2
//Number of slimepits
#define SLIMEPITS 3

#define ZERO           0

//Attr bitfield tags
//For a cell...
#define ISCELL 		256
#define ISVISIBLE 	128
#define ISWUMPUS 	64
#define ISBLOODSPOT 32
#define ISGREEN 	16
#define ISSLIMEPIT 	8

//For a tunnel
#define ISRIGHTHANDED 	64
#define FROMEAST 		32
#define FROMWEST 		16
#define FROMNORTH 		8
#define FROMSOUTH 		4
	
//For the status byte
#define GAMEINPROGRESS 1
#define TELEPORT       2
#define INVISIBLE	   4
